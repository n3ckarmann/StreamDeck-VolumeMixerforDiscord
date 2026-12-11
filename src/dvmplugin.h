#pragma once

#include <qtstreamdeck2/qstreamdeckplugin.h>
#include <qtdiscordipc/qdiscord.h>
#include <QSettings>

#include "declares.h"
#include "voicechannelmember.h"
#include "dvmdevice.h"

class DVMPlugin : public QStreamDeckPluginT<DVMDevice> {
Q_OBJECT

public:
	DVMPlugin();
	~DVMPlugin();

public slots:
	/// Attempts to connect to Discord
	void connectToDiscord();

	/// Reloads all channel member data
	void updateChannelMembersData();

public:
	/// Localized, human readable text for the current Discord connection problem (for button titles)
	QString connectionStatusText() const;

public:
	static constexpr const char *originalProjectUrl = "https://github.com/CZDanol/StreamDeck-DiscordVolumeMixer2";
	static constexpr const char *setupGuideUrl = "https://github.com/n3ckarmann/StreamDeck-VolumeMixerforDiscord#setting-up-the-discord-app";

public:
	/// Processes voice state update for the user itself
	void updateSelfVoiceState(const QDiscordMessage &msg);

	void adjustVoiceChannelMemberVolume(VoiceChannelMember &vcm, float stepSize, int numSteps);

	/// Mutes/unmutes the own microphone in Discord
	void setMicrophoneMuted(bool muted);

	/// Deafens/undeafens oneself in Discord
	void setDeafened(bool deafened);

	/// Asks Discord for the current mute/deafen state
	void refreshVoiceSettings();

public:
	QDiscord discord;

public:
	QString currentVoiceChannelID;
	QMap<QString, VoiceChannelMember> voiceChannelMembers;
	QSet<QString> speakingVoiceChannelMembers;

	int voiceChannelMemberIxOffset = 0;

public:
	bool isDeafened = false;
	bool isMicrophoneMuted = false;

signals:
	/// Updates text & states of all user related buttons
	void buttonsUpdateRequested();

private:
	void updateCurrentVoiceChannel(const QString &newVoiceChannel);

	/// Sends SET_VOICE_SETTINGS and takes the resulting state from Discord's reply
	void sendVoiceSettings(const QJsonObject &args);

	/// Takes mute/deafen from a voice settings object sent by Discord
	void applyVoiceSettings(const QJsonObject &data);

private slots:
	void onInitialized();
	void onDiscordMessageReceived(const QDiscordMessage &msg);
	void onStreamDeckEventReceived(const QStreamDeckEvent &e);

private:
	static constexpr int minReconnectInterval = 2500;
	static constexpr int maxReconnectInterval = 30000;
	/// While Discord is not running, check more often so we connect quickly after it is started
	static constexpr int maxReconnectIntervalNoDiscord = 5000;

private:
	QTimer discordConnectTimeoutTimer_;
	QTimer discordReconnectTimer_;

	/// Counts SET_VOICE_SETTINGS commands, so a reply to an older press does not overwrite a newer one
	int voiceSettingsRequest_ = 0;

};
