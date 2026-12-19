#include "dvmplugin.h"

#include "dvmdevice.h"
#include "i18n.h"

#include "action/action_openmixer.h"
#include "action/action_vcminfo.h"
#include "action/action_vcmvolume.h"
#include "action/action_vcmpaging.h"
#include "action/action_back.h"
#include "action/action_deafen.h"
#include "action/action_microphone.h"
#include "action/action_speakinginfo.h"

DVMPlugin::DVMPlugin() {
	registerActionType<Action_OpenMixer>("com.n3ckarmann.volumemixer.openmixer");
	registerActionType<Action_VCMInfo>("com.n3ckarmann.volumemixer.user");
	registerActionType<Action_VCMVolume>("com.n3ckarmann.volumemixer.volumeup");
	registerActionType<Action_VCMVolume>("com.n3ckarmann.volumemixer.volumedown");
	registerActionType<Action_VCMPaging>("com.n3ckarmann.volumemixer.nextpage");
	registerActionType<Action_VCMPaging>("com.n3ckarmann.volumemixer.previouspage");
	registerActionType<Action_Back>("com.n3ckarmann.volumemixer.back");
	registerActionType<Action_Microphone>("com.n3ckarmann.volumemixer.microphone");
	registerActionType<Action_Deafen>("com.n3ckarmann.volumemixer.deafen");
	registerActionType<Action_SpeakingInfo>("com.n3ckarmann.volumemixer.speakinginfo");

	connect(this, &QStreamDeckPlugin::initialized, this, &DVMPlugin::onInitialized);
	connect(this, &QStreamDeckPlugin::eventReceived, this, &DVMPlugin::onStreamDeckEventReceived);

	// Client ID/secret might have been just filled in -> try connecting again
	connect(this, &QStreamDeckPlugin::globalSettingsChanged, this, [this] {
		if(!discord.isConnected() && !discord.isConnecting())
			discordReconnectTimer_.start();
	});

	connect(&discord, &QDiscord::messageReceived, this, &DVMPlugin::onDiscordMessageReceived);
	connect(&discord, &QDiscord::avatarReady, this, &DVMPlugin::buttonsUpdateRequested);
	connect(&discord, &QDiscord::connectionStateChanged, this, &DVMPlugin::buttonsUpdateRequested);
	connect(&discord, &QDiscord::disconnected, this, [this] {
		currentVoiceChannelID.clear();
		voiceChannelMembers.clear();
		speakingVoiceChannelMembers.clear();
		voiceChannelMemberIxOffset = 0;

		discordReconnectTimer_.start(minReconnectInterval);

		emit buttonsUpdateRequested();
	});

	discordConnectTimeoutTimer_.setSingleShot(true);
	discordConnectTimeoutTimer_.setInterval(2000);

	discordReconnectTimer_.setInterval(minReconnectInterval);
	discordReconnectTimer_.callOnTimeout(this, &DVMPlugin::connectToDiscord);
	discordReconnectTimer_.start();
}

DVMPlugin::~DVMPlugin() {

}

void DVMPlugin::connectToDiscord() {
	// The connection attempt processes events, so this can get called again from the timer or a button press meanwhile
	if(discord.isConnected() || discord.isConnecting())
		return;

	discordReconnectTimer_.stop();
	emit buttonsUpdateRequested();

	if(discord.connect(globalSetting("client_id").toString(), globalSetting("client_secret").toString())) {
		// Subscribe to voice channel select event
		discord.sendCommand(+QDiscord::CommandType::subscribe, {}, QJsonObject{
			{"evt", "VOICE_CHANNEL_SELECT"},
		});

		// Mute/deafen changed in Discord itself, by a hotkey, or by Discord restoring the microphone after undeafen
		discord.sendCommand(+QDiscord::CommandType::subscribe, {}, QJsonObject{
			{"evt", "VOICE_SETTINGS_UPDATE"},
		});

		refreshVoiceSettings();

		updateChannelMembersData();
		discordReconnectTimer_.stop();
		discordReconnectTimer_.setInterval(minReconnectInterval);
	}
	else {
		emit buttonsUpdateRequested();

		// Retrying configuration/authorization errors automatically would just keep opening the Discord authorization dialog.
		// Those are retried when the user presses a button instead (see onStreamDeckEventReceived).
		static const QSet<QString> noAutoRetryErrors{"ERR 0", "ERR 2", "ERR 4", "ERR 5", "ERR 6", "ERR 7"};
		// Back off while Discord is not running, so we don't hammer the pipes all the time
		const QString err = discord.connectionError();
		if(!noAutoRetryErrors.contains(err))
			discordReconnectTimer_.start(qMin(discordReconnectTimer_.interval() * 2, err == "ERR 1" ? maxReconnectIntervalNoDiscord : maxReconnectInterval));
	}
}

QString DVMPlugin::connectionStatusText() const {
	static const QHash<QString, const char *> keys{
		{"CONNECTING",   "status.connecting"},
		{"AUTHORIZE",    "status.authorize"},
		{"ERR 0",        "status.setup"},
		{"ERR 1",        "status.noDiscord"},
		{"ERR 2",        "status.badClient"},
		{"ERR 3",        "status.noInternet"},
		{"ERR 4",        "status.declined"},
		{"ERR 5",        "status.badSecret"},
		{"ERR 6",        "status.loginFailed"},
		{"ERR 7",        "status.loginFailed"},
		{"ERR 8",        "status.notReady"},
		{"DISCONNECTED", "status.disconnected"},
	};

	const QString err = discord.connectionError();
	if(const char *key = keys.value(err))
		return I18n::tr(key);

	return err.isEmpty() ? I18n::tr("status.disconnected") : err;
}

void DVMPlugin::updateChannelMembersData() {
	QDiscordReply *r = discord.sendCommand(+QDiscord::CommandType::getSelectedVoiceChannel);
	connect(r, &QDiscordReply::success, this, [this](const QDiscordMessage &msg) {
		updateCurrentVoiceChannel(msg.data["id"].toString());

		// Update voice channel member list
		{
			const auto arr = msg.data["voice_states"].toArray();

			voiceChannelMembers.clear();

			for(const auto &v: arr) {
				const VoiceChannelMember vs = VoiceChannelMember::fromJson(v.toObject());
				if(vs.userID != discord.userID())
					voiceChannelMembers.insert(vs.userID, vs);
			}
		}

		if(voiceChannelMemberIxOffset >= voiceChannelMembers.size())
			voiceChannelMemberIxOffset = 0;

		emit buttonsUpdateRequested();
	});
}

void DVMPlugin::updateSelfVoiceState(const QDiscordMessage &msg) {
	const QJsonObject json = msg.data;

	if(auto v = json["voice_state"]["self_mute"]; !v.isNull())
		isMicrophoneMuted = v.toBool();

	if(auto v = json["voice_state"]["self_deaf"]; !v.isNull())
		isDeafened = v.toBool();
}

void DVMPlugin::adjustVoiceChannelMemberVolume(VoiceChannelMember &vcm, float stepSize, int numSteps) {
	const float step = globalSetting("voiceChannelVolumeButtonStep").toInt();
	float newVolume = vcm.volume + stepSize * numSteps;
	newVolume = qBound(QDiscord::minVoiceVolume, newVolume, QDiscord::maxVoiceVolume);
	newVolume = qRound(newVolume / stepSize) * stepSize;

	if(newVolume != vcm.volume || vcm.isMuted) {
		vcm.volume = newVolume;
		vcm.isMuted = false;

		discord.sendCommand(+QDiscord::CommandType::setUserVoiceSettings, QJsonObject{
			{"user_id", vcm.userID},
			{"volume",  QDiscord::uiToIPCVolume(newVolume)},
			{"mute",    false},
		});
		emit buttonsUpdateRequested();
	}
}

void DVMPlugin::setMicrophoneMuted(bool muted) {
	QJsonObject args{{"mute", muted}};

	// Like in Discord: turning the microphone on while deafened also undeafens
	if(!muted && isDeafened) {
		args["deaf"] = false;
		isDeafened = false;
	}

	isMicrophoneMuted = muted;
	sendVoiceSettings(args);
}

void DVMPlugin::setDeafened(bool deafened) {
	// Deafening always mutes. When undeafening, Discord restores the previous microphone state and tells us in its reply.
	isDeafened = deafened;
	isMicrophoneMuted |= deafened;
	sendVoiceSettings({{"deaf", deafened}});
}

void DVMPlugin::refreshVoiceSettings() {
	QDiscordReply *r = discord.sendCommand(+QDiscord::CommandType::getVoiceSettings);
	connect(r, &QDiscordReply::success, this, [this](const QDiscordMessage &msg) {
		applyVoiceSettings(msg.data);
	});
}

void DVMPlugin::sendVoiceSettings(const QJsonObject &args) {
	const int request = ++voiceSettingsRequest_;

	// Show the expected state right away, the reply then brings the real one
	emit buttonsUpdateRequested();

	QDiscordReply *r = discord.sendCommand(+QDiscord::CommandType::setVoiceSettings, args);
	connect(r, &QDiscordReply::success, this, [this, request](const QDiscordMessage &msg) {
		if(request == voiceSettingsRequest_)
			applyVoiceSettings(msg.data);
	});
	connect(r, &QDiscordReply::error, this, [this, request] {
		if(request == voiceSettingsRequest_)
			refreshVoiceSettings();
	});
}

void DVMPlugin::applyVoiceSettings(const QJsonObject &data) {
	if(const auto v = data["mute"]; v.isBool())
		isMicrophoneMuted = v.toBool();

	if(const auto v = data["deaf"]; v.isBool())
		isDeafened = v.toBool();

	emit buttonsUpdateRequested();
}

void DVMPlugin::updateCurrentVoiceChannel(const QString &newVoiceChannel) {
	// If the channel changed, update event subscribtions
	if(newVoiceChannel == currentVoiceChannelID)
		return;

	static const QStringList events{
		"VOICE_STATE_UPDATE", "VOICE_STATE_CREATE", "VOICE_STATE_DELETE", "SPEAKING_START", "SPEAKING_STOP"
	};
	const auto evf = [&](const QString &cmd) {
		const QJsonObject args{{"channel_id", currentVoiceChannelID}};
		for(const QString &e: events)
			discord.sendCommand(cmd, args, {{"evt", e}});
	};

	if(!currentVoiceChannelID.isEmpty())
		evf(+QDiscord::CommandType::unsubscribe);

	currentVoiceChannelID = newVoiceChannel;

	if(!currentVoiceChannelID.isEmpty())
		evf(+QDiscord::CommandType::subscribe);
}

void DVMPlugin::onDiscordMessageReceived(const QDiscordMessage &msg) {
	using ET = QDiscordMessage::EventType;

	switch(msg.event) {

		// Voice channel changed
		case ET::voiceChannelSelect:
			updateCurrentVoiceChannel(msg.data["channel_id"].toString());
			updateChannelMembersData();
			break;

		case ET::voiceStateCreate: {
			const auto m = VoiceChannelMember::fromJson(msg.data);
			if(m.userID == discord.userID())
				updateSelfVoiceState(msg);

			else
				voiceChannelMembers.insert(m.userID, m);

			break;
		}

		case ET::voiceStateUpdate: {
			const auto m = VoiceChannelMember::fromJson(msg.data);
			if(m.userID == discord.userID())
				updateSelfVoiceState(msg);

			else if(voiceChannelMembers.contains(m.userID))
				voiceChannelMembers.insert(m.userID, m);

			break;
		}

		case ET::voiceStateDelete: {
			const auto voiceData = VoiceChannelMember::fromJson(msg.data);
			voiceChannelMembers.remove(voiceData.userID);
			if(voiceChannelMemberIxOffset >= voiceChannelMembers.size())
				voiceChannelMemberIxOffset = 0;

			/*
			 * Bug workaround - when voice state delete reports the current user, it possibly means that the user has been moved by admin to another voice channel, which does not trigger the VOICE_CHANNEL_SELECT event.
			 * So in this case, we requery everything.
			 * */
			if(voiceData.userID == discord.userID())
				updateChannelMembersData();

			break;
		}

		case ET::speakingStart:
			speakingVoiceChannelMembers.insert(msg.data["user_id"].toString());
			break;

		case ET::speakingStop:
			speakingVoiceChannelMembers.remove(msg.data["user_id"].toString());
			break;

		case ET::voiceSettingsUpdate:
			applyVoiceSettings(msg.data);
			break;

		default:
			return;

	}

	emit buttonsUpdateRequested();
}

void DVMPlugin::onInitialized() {
	I18n::setLanguage(language());

	setGlobalSettingDefault("voiceChannelVolumeButtonStep", 5);
	setGlobalSettingDefault("voiceChannelVolumeEncoderStep", 5);

	connectToDiscord();
}

void DVMPlugin::onStreamDeckEventReceived(const QStreamDeckEvent &e) {
	using ET = QStreamDeckEvent::EventType;

	// Try connecting to discord whenever any button is pressed
	if(!discord.isConnected() && !discordConnectTimeoutTimer_.isActive() && (e.eventType == ET::touchTap || e.eventType == ET::keyDown || e.eventType == ET::dialDown || e.eventType == ET::dialUp || e.eventType == ET::dialRotate)) {
		discordConnectTimeoutTimer_.start();
		connectToDiscord();
	}
}
