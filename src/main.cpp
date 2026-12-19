#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <string>
#include <utility>
#include <vector>

using namespace geode::prelude;

class RealRewardsPopup : public geode::Popup {
protected:
    TextInput* m_amountInput = nullptr;
    CCLabelBMFont* m_statusLabel = nullptr;

    bool init(float width, float height) {
        if (!Popup::init(width, height)) return false;

        this->setTitle("Real GD Rewards (Local)");
        auto winSize = m_mainLayer->getContentSize();

        // Amount input
        auto amtLabel = CCLabelBMFont::create("Amount:", "bigFont.fnt");
        amtLabel->setScale(0.45f);
        amtLabel->setPosition({ winSize.width / 2 - 75.f, winSize.height - 55.f });
        m_mainLayer->addChild(amtLabel);

        m_amountInput = TextInput::create(120.f, "1000");
        m_amountInput->setFilter("0123456789-");
        m_amountInput->setString("1000");
        m_amountInput->setPosition({ winSize.width / 2 + 25.f, winSize.height - 55.f });
        m_mainLayer->addChild(m_amountInput);

        // Status label showing current balances
        m_statusLabel = CCLabelBMFont::create("", "chatFont.fnt");
        m_statusLabel->setScale(0.75f);
        m_statusLabel->setPosition({ winSize.width / 2, 24.f });
        m_mainLayer->addChild(m_statusLabel);

        // Row 1: Mana Orbs & Diamonds (+ Diamond Shards)
        auto row1 = CCMenu::create();
        row1->setPosition({ winSize.width / 2, winSize.height - 105.f });
        row1->setLayout(RowLayout::create()->setGap(12.f));

        auto orbsBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Add Orbs", "goldFont.fnt", "GJ_button_01.png", 0.7f),
            this, menu_selector(RealRewardsPopup::onAddOrbs)
        );
        auto diamondsBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Add Diamonds", "goldFont.fnt", "GJ_button_02.png", 0.65f),
            this, menu_selector(RealRewardsPopup::onAddDiamonds)
        );
        row1->addChild(orbsBtn);
        row1->addChild(diamondsBtn);
        row1->updateLayout();
        m_mainLayer->addChild(row1);

        // Row 2: Shards of Power (Fire, Ice, Poison, Shadow, Lava)
        auto row2 = CCMenu::create();
        row2->setPosition({ winSize.width / 2, winSize.height - 160.f });
        row2->setLayout(RowLayout::create()->setGap(6.f));

        const std::vector<std::pair<const char*, int>> shards = {
            {"Fire", 16},
            {"Ice", 17},
            {"Poison", 18},
            {"Shadow", 19},
            {"Lava", 20}
        };

        for (auto const& [name, statId] : shards) {
            auto btn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create(name, "goldFont.fnt", "GJ_button_04.png", 0.52f),
                this, menu_selector(RealRewardsPopup::onAddShard)
            );
            btn->setTag(statId);
            row2->addChild(btn);
        }
        row2->updateLayout();
        m_mainLayer->addChild(row2);

        this->refreshStatus();
        return true;
    }

    int parseAmount() {
        std::string s = m_amountInput->getString();
        if (s.empty()) return 0;
        try {
            return std::stoi(s);
        } catch (...) {
            return 0;
        }
    }

    void grantStat(const char* statKey, int amount) {
        if (amount == 0) return;
        auto gsm = GameStatsManager::sharedState();
        gsm->incrementStat(statKey, amount);
        GameManager::get()->save();
    }

    void refreshStatus() {
        auto gsm = GameStatsManager::sharedState();
        int orbs = gsm->getStat("14");
        int diamonds = gsm->getStat("13");
        int diamondShards = gsm->getStat("29");
        m_statusLabel->setString(
            fmt::format("Orbs: {} | Diamonds: {} | D-Shards: {}", orbs, diamonds, diamondShards).c_str()
        );
    }

    void onAddOrbs(CCObject*) {
        int amt = this->parseAmount();
        if (amt == 0) return;
        this->grantStat("14", amt);
        this->refreshStatus();
    }

    void onAddDiamonds(CCObject*) {
        int amt = this->parseAmount();
        if (amt == 0) return;
        // "13" = total Diamonds, "29" = spendable Diamond Shards
        this->grantStat("13", amt);
        this->grantStat("29", amt);
        this->refreshStatus();
    }

    void onAddShard(CCObject* sender) {
        int amt = this->parseAmount();
        if (amt == 0) return;
        int statId = sender->getTag();
        std::string key = std::to_string(statId);
        this->grantStat(key.c_str(), amt);
        this->refreshStatus();
    }

public:
    static RealRewardsPopup* create() {
        auto ret = new RealRewardsPopup();
        if (ret && ret->init(380.f, 240.f)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class $modify(RealRewardsMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto menu = this->getChildByID("right-side-menu");
        if (!menu) return true;

        auto spr = CircleButtonSprite::createWithSpriteFrameName(
            "GJ_diamondsIcon_001.png", 1.f, CircleBaseColor::Blue, CircleBaseSize::MediumAlt
        );
        auto btn = CCMenuItemSpriteExtra::create(
            spr, this, menu_selector(RealRewardsMenuLayer::onOpenRewards)
        );
        btn->setID("real-rewards-btn"_spr);
        menu->addChild(btn);
        menu->updateLayout();

        return true;
    }

    void onOpenRewards(CCObject*) {
        if (auto popup = RealRewardsPopup::create()) {
            popup->show();
        }
    }
};
