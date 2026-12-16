// Frame Window Counter - a "non-GD style" frame counter for Geometry Dash (Geode)
//
// Every time you click (or release), the mod measures how many physics steps
// (frames at 240 Hz) passed since your previous input and sorts that gap into
// a bucket:  9-12, 7-8, 5-6, 4, 3, 2, 1.  A gap of 1 frame is a "1 frame" hard jump.
// The counts are shown top-left, and a colored ring with the gap number is
// drawn on the level at every click.

#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

#include <array>
#include <cmath>
#include <string>

using namespace geode::prelude;

namespace {
	constexpr int BUCKET_COUNT = 7;

	// Display order (top to bottom), same as the screenshot.
	constexpr std::array<const char*, BUCKET_COUNT> BUCKET_NAMES = {
		"9-12:", "7-8:", "5-6:", "4:", "3:", "2:", "1:"
	};

	// Colors sampled from the example image.
	constexpr std::array<ccColor3B, BUCKET_COUNT> BUCKET_COLORS = {{
		{125, 125, 255}, // 9-12  purple/blue
		{140, 200, 255}, // 7-8   light blue
		{110, 255, 120}, // 5-6   green
		{255, 255, 255}, // 4     white
		{255, 240, 90},  // 3     yellow
		{255, 165, 50},  // 2     orange
		{255, 85, 85},   // 1     red
	}};

	// Maps a frame gap to a row index above, or -1 if it isn't tracked.
	int bucketOf(int gap) {
		if (gap >= 9 && gap <= 12) return 0;
		if (gap >= 7 && gap <= 8) return 1;
		if (gap >= 5 && gap <= 6) return 2;
		if (gap == 4) return 3;
		if (gap == 3) return 4;
		if (gap == 2) return 5;
		if (gap == 1) return 6;
		return -1;
	}
}

class $modify(FCPlayLayer, PlayLayer) {
	struct Fields {
		std::array<int, BUCKET_COUNT> counts{};
		std::array<CCLabelBMFont*, BUCKET_COUNT> countLabels{};
		std::array<int, 2> lastStep{-1, -1}; // [0] = player 1, [1] = player 2
		int step = 0;
		CCNode* overlay = nullptr;
		CCNode* ringLayer = nullptr;
	};

	void setupHasCompleted() {
		PlayLayer::setupHasCompleted();
		auto f = m_fields.self();

		// ---- Click rings live inside the object layer so they scroll with the level ----
		f->ringLayer = CCNode::create();
		m_objectLayer->addChild(f->ringLayer, 1000);

		// ---- Overlay lives on the UI layer ----
		f->overlay = CCNode::create();
		f->overlay->setID("frame-window-counter"_spr);
		f->overlay->setVisible(Mod::get()->getSettingValue<bool>("show-overlay"));
		m_uiLayer->addChild(f->overlay, 100);

		auto winSize = CCDirector::get()->getWinSize();
		float scale = static_cast<float>(Mod::get()->getSettingValue<double>("overlay-scale"));
		auto opacity = static_cast<GLubyte>(Mod::get()->getSettingValue<int64_t>("overlay-opacity"));

		float rowH = 44.f * scale;
		float labelRight = 8.f + 130.f * scale;
		float topY = winSize.height - 14.f - 10.f * scale;

		for (int i = 0; i < BUCKET_COUNT; i++) {
			float y = topY - i * rowH;

			auto name = CCLabelBMFont::create(BUCKET_NAMES[i], "bigFont.fnt");
			name->setScale(scale);
			name->setColor(BUCKET_COLORS[i]);
			name->setOpacity(opacity);
			name->setAnchorPoint({1.f, 0.5f});
			name->setPosition({labelRight, y});
			f->overlay->addChild(name);

			auto count = CCLabelBMFont::create("0", "bigFont.fnt");
			count->setScale(scale);
			count->setColor(BUCKET_COLORS[i]);
			count->setOpacity(opacity);
			count->setAnchorPoint({0.f, 0.5f});
			count->setPosition({labelRight + 12.f * scale, y});
			f->overlay->addChild(count);
			f->countLabels[i] = count;
		}
	}

	void resetLevel() {
		PlayLayer::resetLevel();
		auto f = m_fields.self();

		// Gaps must never be measured across a restart / checkpoint load.
		f->step = 0;
		f->lastStep = {-1, -1};

		if (Mod::get()->getSettingValue<bool>("reset-on-death")) {
			f->counts.fill(0);
			for (auto label : f->countLabels) {
				if (label) label->setString("0");
			}
		}
		if (f->ringLayer) f->ringLayer->removeAllChildren();
	}

	// Called once per physics step (see GJBaseGameLayer hook below).
	void fcTick() {
		m_fields->step++;
	}

	// Called whenever the jump button is pressed/released.
	void fcRecordInput(bool isPlayer1) {
		auto f = m_fields.self();
		int idx = isPlayer1 ? 0 : 1;

		if (f->lastStep[idx] >= 0) {
			int gap = f->step - f->lastStep[idx];
			int b = bucketOf(gap);
			if (b >= 0) {
				f->counts[b]++;
				if (f->countLabels[b]) {
					f->countLabels[b]->setString(std::to_string(f->counts[b]).c_str());
				}
				if (Mod::get()->getSettingValue<bool>("show-rings")) {
					this->fcSpawnRing(isPlayer1, gap, b);
				}
			}
		}
		f->lastStep[idx] = f->step;
	}

	void fcSpawnRing(bool isPlayer1, int gap, int bucket) {
		auto f = m_fields.self();
		if (!f->ringLayer) return;

		auto player = isPlayer1 ? m_player1 : m_player2;
		if (!player) return;

		// Keep memory bounded on very long runs.
		if (f->ringLayer->getChildrenCount() > 1500) {
			if (auto first = static_cast<CCNode*>(f->ringLayer->getChildren()->objectAtIndex(0))) {
				f->ringLayer->removeChild(first);
			}
		}

		auto color = BUCKET_COLORS[bucket];
		auto color4 = ccc4f(color.r / 255.f, color.g / 255.f, color.b / 255.f, 1.f);

		auto node = CCNode::create();
		node->setPosition(player->getPosition());

		// Ring (polygon outline, transparent fill)
		auto draw = CCDrawNode::create();
		constexpr int SEGMENTS = 32;
		constexpr float RADIUS = 9.f;
		CCPoint verts[SEGMENTS];
		for (int i = 0; i < SEGMENTS; i++) {
			float a = (2.f * static_cast<float>(M_PI) * i) / SEGMENTS;
			verts[i] = ccp(std::cos(a) * RADIUS, std::sin(a) * RADIUS);
		}
		draw->drawPolygon(verts, SEGMENTS, ccc4f(0.f, 0.f, 0.f, 0.f), 2.5f, color4);
		node->addChild(draw);

		// Gap number to the left of the ring
		auto label = CCLabelBMFont::create(std::to_string(gap).c_str(), "bigFont.fnt");
		label->setScale(0.35f);
		label->setColor(color);
		label->setAnchorPoint({1.f, 0.5f});
		label->setPosition({-RADIUS - 4.f, 0.f});
		node->addChild(label);

		f->ringLayer->addChild(node);
	}
};

class $modify(FCBaseGameLayer, GJBaseGameLayer) {
	// Returns our PlayLayer wrapper only if *this* is the active PlayLayer (not the editor).
	FCPlayLayer* fcPlay() {
		auto pl = PlayLayer::get();
		if (!pl || static_cast<GJBaseGameLayer*>(pl) != this) return nullptr;
		return static_cast<FCPlayLayer*>(pl);
	}

	// Runs once per physics step -> our frame clock (240 steps per second at default TPS).
	void processCommands(float dt) {
		if (auto pl = this->fcPlay()) pl->fcTick();
		GJBaseGameLayer::processCommands(dt);
	}

	void handleButton(bool down, int button, bool isPlayer1) {
		GJBaseGameLayer::handleButton(down, button, isPlayer1);

		if (button != 1) return; // 1 = jump
		auto pl = this->fcPlay();
		if (!pl) return;
		if (!down && !Mod::get()->getSettingValue<bool>("count-releases")) return;
		pl->fcRecordInput(isPlayer1);
	}
};
