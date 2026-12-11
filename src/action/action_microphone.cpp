#include "action_microphone.h"

#include "dvmplugin.h"

Action_Microphone::Action_Microphone() {
	connect(this, &QStreamDeckAction::keyDown, this, &Action_Microphone::onPressed);
	connect(this, &QStreamDeckAction::keyUp, this, &Action_Microphone::onReleased);
}

void Action_Microphone::update() {
	updateConnectionBadge({"mic_on", "mic_off"});

	if(const int newState = plugin()->isMicrophoneMuted; state_ != newState) {
		state_ = newState;
		setState(newState);
	}
}

void Action_Microphone::onPressed() {
	plugin()->setMicrophoneMuted(!plugin()->isMicrophoneMuted);
}

void Action_Microphone::onReleased() {
	setState(state_);
}
