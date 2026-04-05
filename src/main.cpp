#include <nlohmann/json.hpp>
#include <Geode/Loader.hpp>
#include <Geode/cocos/label_nodes/CCLabelBMFont.h>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/GJMoreGamesLayer.hpp>

using namespace geode::prelude;

using CreateBMFont_t = cocos2d::CCLabelBMFont* (*)(
	char const* str,
	char const* fntFile,
	float width,
	cocos2d::CCTextAlignment alignment,
	cocos2d::CCPoint imageOffset
);

class Translator {
private:
    nlohmann::json m_langData;
    std::string m_currentLanguage;

public:
    Translator() {
        loadLanguage();
    }

    bool loadLanguage() {
        // Получаем язык из настроек
        m_currentLanguage = Mod::get()->getSettingValue<std::string>("language");

        // Формируем путь к файлу перевода
        std::string path = fmt::format("{}.json", m_currentLanguage);
        auto filePath = Mod::get()->getResourcesDir() / path;

        try {
            std::ifstream file(filePath);
            if (!file.is_open()) {
                log::error("Failed to open translation file: {}", filePath.string());
                return false;
            }

            file >> m_langData;
            file.close();

            log::info("Loaded language: {}", m_currentLanguage);
            return true;

        }
        catch (const std::exception& e) {
            log::error("Failed to parse translation file: {}", e.what());
            return false;
        }
    }

    std::string get(const std::string& key) const {
        if (m_langData.contains(key) && m_langData[key].is_string()) {
            return m_langData[key].get<std::string>();
        }

        log::warn("Translation key not found: {}", key);
        return key;
    }

    std::string getCurrentLanguage() const {
        return m_currentLanguage;
    }
};

static Translator g_translator;

cocos2d::CCLabelBMFont* __fastcall CreateBMFontHook(
    cocos2d::CCLabelBMFont* self,
    cocos2d::CCLabelBMFont* edx,
    char const* str,
    char const* fntFile,
    float width,
    cocos2d::CCTextAlignment alignment,
    cocos2d::CCPoint imageOffset,
    CreateBMFont_t original
) {
    const char* translated = g_translator.get(str).c_str();
    return original(translated, fntFile, width, alignment, imageOffset);
}

$onLoad {
    auto createAddr = geode::addresser:getNonVirtual(
        &cocos2d::CCLabelBMFont::create
    );

    if (createAddr) {
        Mod::get()->addHook(
            createAddr,
            &createBMFontHook,
            "CCLabelBMFont::create translation hook"
        );
    }
}

class $modify(GJMoreGamesLayer) {
    void onMoreGames(CCObject * sender) {
        log::info("Boop!");
        
    }
};