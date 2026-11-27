#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>

using namespace geode::prelude;

class $modify(SpamBufferLayer, GJBaseGameLayer) {
	struct Fields {
		bool held[2] = {false, false};   // is the player physically holding the button
		bool pressed[2] = {false, false}; // what we last told the game
		int counter[2] = {0, 0};
		bool injecting = false;
	};

	void handleButton(bool down, int button, bool isPlayer1) {
		auto f = m_fields.self();
		if (!f->injecting && button == 1) {
			int i = isPlayer1 ? 0 : 1;
			f->held[i] = down;
			f->counter[i] = 0;
			f->pressed[i] = down;
		}
		GJBaseGameLayer::handleButton(down, button, isPlayer1);
	}

	void processCommands(float dt) {
		GJBaseGameLayer::processCommands(dt);

		if (!Mod::get()->getSettingValue<bool>("enabled")) return;

		auto f = m_fields.self();
		int ticks = (int)Mod::get()->getSettingValue<int64_t>("ticks");
		bool p2 = Mod::get()->getSettingValue<bool>("player2");

		for (int i = 0; i < (p2 ? 2 : 1); i++) {
			if (!f->held[i]) continue;

			if (++f->counter[i] >= ticks) {
				f->counter[i] = 0;
				f->pressed[i] = !f->pressed[i];

				f->injecting = true;
				GJBaseGameLayer::handleButton(f->pressed[i], 1, i == 0);
				f->injecting = false;
			}
		}
	}
};

class $modify(SpamBufferPause, PauseLayer) {
	void customSetup() {
		PauseLayer::customSetup();

		auto menu = CCMenu::create();
		menu->setID("spam-buffer-menu"_spr);
		menu->setPosition({0.f, 0.f});

		auto toggler = CCMenuItemToggler::createWithStandardSprites(
			this, menu_selector(SpamBufferPause::onSpamToggle), 0.8f
		);
		toggler->toggle(Mod::get()->getSettingValue<bool>("enabled"));
		toggler->setPosition({28.f, 24.f});
		menu->addChild(toggler);

		auto label = CCLabelBMFont::create("Spam", "bigFont.fnt");
		label->setScale(0.45f);
		label->setPosition({28.f, 50.f});
		menu->addChild(label);

		this->addChild(menu);
	}

	void onSpamToggle(CCObject* sender) {
		// GD calls this before the toggler flips, so isToggled() is the old state
		auto toggler = static_cast<CCMenuItemToggler*>(sender);
		Mod::get()->setSettingValue<bool>("enabled", !toggler->isToggled());
	}
};
