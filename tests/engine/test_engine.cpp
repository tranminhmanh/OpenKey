#include <cstdint>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "Engine.h"

// Global settings expected by OpenKey C++ engine (declared extern in Engine.h)
int vLanguage = 1;
int vInputType = vTelex;
int vFreeMark = 0;
int vCodeTable = 0;
int vSwitchKeyStatus = 0;
int vCheckSpelling = 1;
int vUseModernOrthography = 1;
int vQuickTelex = 0;
int vRestoreIfWrongSpelling = 0;
int vFixRecommendBrowser = 0;
int vUseMacro = 0;
int vUseMacroInEnglishMode = 0;
int vAutoCapsMacro = 0;
int vUseSmartSwitchKey = 0;
int vUpperCaseFirstChar = 0;
int vTempOffSpelling = 0;
int vAllowConsonantZFWJ = 0;
int vQuickStartConsonant = 0;
int vQuickEndConsonant = 0;
int vRememberCode = 0;
int vOtherLanguage = 0;
int vTempOffOpenKey = 0;

namespace {

void resetEngineDefaults() {
    vLanguage = 1;
    vInputType = vTelex;
    vFreeMark = 0;
    vCodeTable = 0;
    vSwitchKeyStatus = 0;
    vCheckSpelling = 1;
    vUseModernOrthography = 1;
    vQuickTelex = 0;
    vRestoreIfWrongSpelling = 0;
    vFixRecommendBrowser = 0;
    vUseMacro = 0;
    vUseMacroInEnglishMode = 0;
    vAutoCapsMacro = 0;
    vUseSmartSwitchKey = 0;
    vUpperCaseFirstChar = 0;
    vTempOffSpelling = 0;
    vAllowConsonantZFWJ = 0;
    vQuickStartConsonant = 0;
    vQuickEndConsonant = 0;
    vRememberCode = 0;
    vOtherLanguage = 0;
    vTempOffOpenKey = 0;

    initMacroMap(nullptr, 0);

    convertToolDontAlertWhenCompleted = false;
    convertToolToAllCaps = false;
    convertToolToAllNonCaps = false;
    convertToolToCapsFirstLetter = false;
    convertToolToCapsEachWord = false;
    convertToolRemoveMark = false;
    convertToolFromCode = 0;
    convertToolToCode = 0;
    convertToolHotKey = 0;
}

void appendUtf8(std::string& out, uint32_t cp) {
    if (cp <= 0x7F) {
        out.push_back(static_cast<char>(cp));
    } else if (cp <= 0x7FF) {
        out.push_back(static_cast<char>(0xC0 | ((cp >> 6) & 0x1F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp <= 0xFFFF) {
        out.push_back(static_cast<char>(0xE0 | ((cp >> 12) & 0x0F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | ((cp >> 18) & 0x07)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

uint32_t decodeEngineCharUnicode(Uint32 raw) {
    if (raw & PURE_CHARACTER_MASK) {
        return raw & 0xFFFF;
    }
    if (!(raw & CHAR_CODE_MASK)) {
        return keyCodeToCharacter(raw);
    }
    return raw & 0xFFFF;
}

std::string trimTrailingNulls(std::string s) {
    while (!s.empty() && s.back() == '\0') {
        s.pop_back();
    }
    return s;
}

// Simulates an application text buffer connected to OpenKey's C++ engine
// (mirrors OpenKey.mm's Unicode mode event handling).
class TypingSession {
public:
    TypingSession() {
        reset();
    }

    void reset() {
        hook_ = static_cast<vKeyHookState*>(vKeyInit());
        startNewSession();
        vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, 0, false);
        hook_->macroKey.clear();
        hook_->macroData.clear();
        buffer_.clear();
    }

    void mouseClick() {
        vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, 0, false);
    }

    void pressKey(char c) {
        Uint16 keyCode = 0;
        Uint8 capsStatus = 0;

        if (c == '\b') {
            keyCode = KEY_DELETE;
        } else if (c == '\n') {
            keyCode = KEY_RETURN;
        } else {
            auto it = _characterMap.find(static_cast<Uint32>(static_cast<unsigned char>(c)));
            if (it == _characterMap.end()) {
                buffer_.push_back(static_cast<unsigned char>(c));
                return;
            }
            Uint32 mapped = it->second;
            keyCode = static_cast<Uint16>(mapped & CHAR_MASK);
            capsStatus = (mapped & CAPS_MASK) ? 1 : 0;
        }

        if (vLanguage == 0) {
            vEnglishMode(vKeyEventState::KeyDown, keyCode, capsStatus != 0, false);
        } else {
            vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, keyCode, capsStatus, false);
        }

        if (hook_->code == vDoNothing) {
            if (keyCode == KEY_DELETE) {
                if (!buffer_.empty()) {
                    buffer_.pop_back();
                }
            } else if (keyCode == KEY_RETURN) {
                buffer_.push_back('\n');
            } else {
                buffer_.push_back(static_cast<unsigned char>(c));
            }
        } else if (hook_->code == vWillProcess ||
                   hook_->code == vRestore ||
                   hook_->code == vRestoreAndStartNewSession) {
            for (int i = 0; i < hook_->backspaceCount && !buffer_.empty(); ++i) {
                buffer_.pop_back();
            }
            for (int i = static_cast<int>(hook_->newCharCount) - 1; i >= 0; --i) {
                uint32_t ch = decodeEngineCharUnicode(hook_->charData[i]);
                if (ch != 0) {
                    buffer_.push_back(ch);
                }
            }
            if (hook_->code == vRestore || hook_->code == vRestoreAndStartNewSession) {
                Uint16 ch = keyCodeToCharacter(keyCode | (capsStatus ? CAPS_MASK : 0));
                if (ch != 0) {
                    buffer_.push_back(ch);
                } else if (keyCode == KEY_RETURN) {
                    buffer_.push_back('\n');
                }
            }
            if (hook_->code == vRestoreAndStartNewSession) {
                startNewSession();
            }
        } else if (hook_->code == vReplaceMaro) {
            for (int i = 0; i < hook_->backspaceCount && !buffer_.empty(); ++i) {
                buffer_.pop_back();
            }
            for (size_t i = 0; i < hook_->macroData.size(); ++i) {
                uint32_t ch = decodeEngineCharUnicode(hook_->macroData[i]);
                if (ch != 0) {
                    buffer_.push_back(ch);
                }
            }
            Uint16 trigger = keyCodeToCharacter(keyCode | (capsStatus ? CAPS_MASK : 0));
            if (trigger != 0) {
                buffer_.push_back(trigger);
            } else if (keyCode == KEY_RETURN) {
                buffer_.push_back('\n');
            }
        }
    }

    std::string type(const std::string& keys) {
        for (char c : keys) {
            pressKey(c);
        }
        return text();
    }

    std::string text() const {
        std::string out;
        for (uint32_t cp : buffer_) {
            appendUtf8(out, cp);
        }
        return out;
    }

private:
    vKeyHookState* hook_ = nullptr;
    std::vector<uint32_t> buffer_;
};

// Lightweight test runner
struct TestCase {
    std::string name;
    std::function<void()> fn;
};

std::vector<TestCase>& testRegistry() {
    static std::vector<TestCase> tests;
    return tests;
}

int g_currentTestFailures = 0;
std::vector<std::string> g_failureMessages;

void recordFailure(const std::string& msg) {
    ++g_currentTestFailures;
    g_failureMessages.push_back(msg);
}

#define EXPECT_EQ(actual, expected)                                                       \
    do {                                                                                  \
        auto _a = (actual);                                                               \
        auto _e = (expected);                                                             \
        if (!(_a == _e)) {                                                                \
            std::ostringstream _oss;                                                      \
            _oss << __FILE__ << ":" << __LINE__ << " EXPECT_EQ failed: actual=\""         \
                 << _a << "\" expected=\"" << _e << "\"";                                 \
            recordFailure(_oss.str());                                                    \
        }                                                                                 \
    } while (0)

#define EXPECT_TRUE(cond)                                                                 \
    do {                                                                                  \
        if (!(cond)) {                                                                    \
            std::ostringstream _oss;                                                      \
            _oss << __FILE__ << ":" << __LINE__ << " EXPECT_TRUE failed: " #cond;         \
            recordFailure(_oss.str());                                                    \
        }                                                                                 \
    } while (0)

#define EXPECT_FALSE(cond)                                                                \
    do {                                                                                  \
        if (cond) {                                                                       \
            std::ostringstream _oss;                                                      \
            _oss << __FILE__ << ":" << __LINE__ << " EXPECT_FALSE failed: " #cond;        \
            recordFailure(_oss.str());                                                    \
        }                                                                                 \
    } while (0)

struct TestRegistrar {
    TestRegistrar(const char* name, std::function<void()> fn) {
        testRegistry().push_back({name, std::move(fn)});
    }
};

#define TEST(name)                                                                        \
    void test_##name();                                                                   \
    static TestRegistrar reg_##name(#name, test_##name);                                  \
    void test_##name()

std::string typeFresh(const std::string& keys) {
    TypingSession session;
    return session.type(keys);
}

// ============================================================================
// 1. Telex Core Tests
// ============================================================================

TEST(Telex_BasicSentenceAndTones) {
    EXPECT_EQ(typeFresh("tieengs vieetj"), std::string(u8"tiếng việt"));
    EXPECT_EQ(typeFresh("xin chaof thees giowis"), std::string(u8"xin chào thế giới"));
    EXPECT_EQ(typeFresh("hoir ngax nawngj"), std::string(u8"hỏi ngã nặng"));
    EXPECT_EQ(typeFresh("ddi ddaau ddos"), std::string(u8"đi đâu đó"));
    EXPECT_EQ(typeFresh("ddawngs cays"), std::string(u8"đắng cáy"));
}

TEST(Telex_ComplexVowelsAndHorn) {
    EXPECT_EQ(typeFresh("nuowcs"), std::string(u8"nước"));
    EXPECT_EQ(typeFresh("nguowif"), std::string(u8"người"));
    EXPECT_EQ(typeFresh("uowng"), std::string(u8"ương"));
    EXPECT_EQ(typeFresh("uwowng"), std::string(u8"ương"));
    EXPECT_EQ(typeFresh("huyeefn"), std::string(u8"huyền"));
    EXPECT_EQ(typeFresh("quyeenf"), std::string(u8"quyền"));
    EXPECT_EQ(typeFresh("giuwax"), std::string(u8"giữa"));
    EXPECT_EQ(typeFresh("thuowr"), std::string(u8"thuở"));
    EXPECT_EQ(typeFresh("muowif"), std::string(u8"mười"));
    EXPECT_EQ(typeFresh("luowngj"), std::string(u8"lượng"));
}

TEST(Telex_UndoAndDoubleKeyRestore) {
    EXPECT_EQ(typeFresh("aa"), std::string(u8"â"));
    EXPECT_EQ(typeFresh("aaa"), std::string(u8"aa"));
    EXPECT_EQ(typeFresh("dd"), std::string(u8"đ"));
    EXPECT_EQ(typeFresh("ddd"), std::string(u8"dd"));
    EXPECT_EQ(typeFresh("ee"), std::string(u8"ê"));
    EXPECT_EQ(typeFresh("eee"), std::string(u8"ee"));
    EXPECT_EQ(typeFresh("oo"), std::string(u8"ô"));
    EXPECT_EQ(typeFresh("ooo"), std::string(u8"oo"));
    EXPECT_EQ(typeFresh("aw"), std::string(u8"ă"));
    EXPECT_EQ(typeFresh("aww"), std::string(u8"aw"));
    EXPECT_EQ(typeFresh("ass"), std::string(u8"as"));
    EXPECT_EQ(typeFresh("tiengss"), std::string(u8"tiengs"));
}

TEST(Telex_RemoveMarkWithZ) {
    EXPECT_EQ(typeFresh("tieengsz"), std::string(u8"tiêng"));
    EXPECT_EQ(typeFresh("chaofz"), std::string(u8"chao"));
}

TEST(Telex_UppercaseAndMixedCase) {
    EXPECT_EQ(typeFresh("Vieetj Nam"), std::string(u8"Việt Nam"));
    EXPECT_EQ(typeFresh("DDANG"), std::string(u8"ĐANG"));
    EXPECT_EQ(typeFresh("TIEENGS VIEETJ"), std::string(u8"TIẾNG VIỆT"));
    EXPECT_EQ(typeFresh("NUOWCS"), std::string(u8"NƯỚC"));
    EXPECT_EQ(typeFresh("DDaau"), std::string(u8"Đâu"));
}

TEST(Telex_ModernVsClassicOrthography) {
    vUseModernOrthography = 1;
    EXPECT_EQ(typeFresh("hoaf"), std::string(u8"hoà"));
    EXPECT_EQ(typeFresh("tuys"), std::string(u8"tuý"));
    EXPECT_EQ(typeFresh("khoer"), std::string(u8"khoẻ"));

    vUseModernOrthography = 0;
    EXPECT_EQ(typeFresh("hoaf"), std::string(u8"hòa"));
    EXPECT_EQ(typeFresh("tuys"), std::string(u8"túy"));
    EXPECT_EQ(typeFresh("khoer"), std::string(u8"khỏe"));
}

TEST(Telex_StandaloneWAndBrackets) {
    EXPECT_EQ(typeFresh("w"), std::string(u8"ư"));
    EXPECT_EQ(typeFresh("ww"), std::string(u8"w"));
    EXPECT_EQ(typeFresh("["), std::string(u8"ơ"));
    EXPECT_EQ(typeFresh("]"), std::string(u8"ư"));
    EXPECT_EQ(typeFresh("[["), std::string(u8"["));
    EXPECT_EQ(typeFresh("]]"), std::string(u8"]"));
}

TEST(Telex_BackspaceAndWordRecovery) {
    // Delete inside a word and re-type tone
    EXPECT_EQ(typeFresh("vieet\btj"), std::string(u8"việt"));
    // Delete space to return to previous word and add mark
    EXPECT_EQ(typeFresh("tieeng \bs"), std::string(u8"tiếng"));
    // Delete all chars then start fresh
    EXPECT_EQ(typeFresh("abc\b\b\bchaof"), std::string(u8"chào"));
}

TEST(Telex_SpellCheckAndRestoreEnglishWords) {
    vCheckSpelling = 1;
    vRestoreIfWrongSpelling = 1;

    EXPECT_EQ(typeFresh("window "), std::string("window "));
    EXPECT_EQ(typeFresh("windows "), std::string("windows "));
    EXPECT_EQ(typeFresh("class "), std::string("class "));
    EXPECT_EQ(typeFresh("terminal "), std::string("terminal "));
    EXPECT_EQ(typeFresh("text "), std::string("text "));
    // Valid Vietnamese still works with restore enabled
    EXPECT_EQ(typeFresh("tieengs vieetj "), std::string(u8"tiếng việt "));
}

TEST(Telex_QuickTelex) {
    vQuickTelex = 1;
    EXPECT_EQ(typeFresh("cco"), std::string("cho"));
    EXPECT_EQ(typeFresh("ggaf"), std::string(u8"già"));
    EXPECT_EQ(typeFresh("kkoong"), std::string(u8"không"));
    EXPECT_EQ(typeFresh("nnuowif"), std::string(u8"người"));
    EXPECT_EQ(typeFresh("ppoor"), std::string(u8"phổ"));
    EXPECT_EQ(typeFresh("qqas"), std::string(u8"quá"));
    EXPECT_EQ(typeFresh("ttanhf"), std::string(u8"thành"));
}

TEST(Telex_QuickStartAndEndConsonant) {
    vQuickStartConsonant = 1;
    EXPECT_EQ(typeFresh("fanh "), std::string("phanh "));
    EXPECT_EQ(typeFresh("jang "), std::string("giang "));
    // In SimpleTelex1 standalone 'w' is disabled so leading 'w' expands to 'qu'
    vInputType = vSimpleTelex1;
    EXPECT_EQ(typeFresh("wen "), std::string("quen "));

    vInputType = vTelex;
    vQuickStartConsonant = 0;
    vQuickEndConsonant = 1;
    EXPECT_EQ(typeFresh("hag "), std::string("hang "));
    EXPECT_EQ(typeFresh("vih "), std::string("vinh "));
    EXPECT_EQ(typeFresh("bak "), std::string("bach "));
}

TEST(Telex_UpperCaseFirstCharAfterPeriod) {
    vUpperCaseFirstChar = 1;
    EXPECT_EQ(typeFresh("xin chaof. tooi laf"), std::string(u8"xin chào. Tôi là"));
}

TEST(Telex_EnglishModeAndTempOffEngine) {
    vLanguage = 0;
    EXPECT_EQ(typeFresh("tiengs vieetj"), std::string("tiengs vieetj"));

    vLanguage = 1;
    TypingSession session;
    vTempOffEngine(true);
    session.type("tiengs ");
    session.type("vieetj");
    EXPECT_EQ(session.text(), std::string(u8"tiengs việt"));
}

// ============================================================================
// 2. VNI Input Method Tests
// ============================================================================

TEST(VNI_BasicWordsAndTones) {
    vInputType = vVNI;
    EXPECT_EQ(typeFresh("tie6ng1 vie6t5"), std::string(u8"tiếng việt"));
    EXPECT_EQ(typeFresh("d9i d9a6u d9o1"), std::string(u8"đi đâu đó"));
    EXPECT_EQ(typeFresh("nu7o7c1 nguo7i2"), std::string(u8"nước người"));
    EXPECT_EQ(typeFresh("ho3i nga4 na8ng5"), std::string(u8"hỏi ngã nặng"));
    EXPECT_EQ(typeFresh("Vie6t5 Nam"), std::string(u8"Việt Nam"));
}

TEST(VNI_RemoveMarkAndUndo) {
    vInputType = vVNI;
    EXPECT_EQ(typeFresh("tieng10"), std::string("tieng"));
    EXPECT_EQ(typeFresh("a66"), std::string("a6"));
    EXPECT_EQ(typeFresh("d99"), std::string("d9"));
}

// ============================================================================
// 3. Simple Telex 1 & 2 Tests
// ============================================================================

TEST(SimpleTelex1_KeepsBracketsLiteral) {
    vInputType = vSimpleTelex1;
    EXPECT_EQ(typeFresh("tieengs vieetj"), std::string(u8"tiếng việt"));
    EXPECT_EQ(typeFresh("[code]"), std::string("[code]"));
    EXPECT_EQ(typeFresh("[test]"), std::string(u8"[tét]"));
}

TEST(SimpleTelex2_KeepsBracketsLiteral) {
    vInputType = vSimpleTelex2;
    EXPECT_EQ(typeFresh("tieengs vieetj"), std::string(u8"tiếng việt"));
    EXPECT_EQ(typeFresh("[code]"), std::string("[code]"));
}

// ============================================================================
// 4. Macro Engine Tests
// ============================================================================

TEST(Macro_CrudAndTypingExpansion) {
    vUseMacro = 1;
    EXPECT_TRUE(addMacro("vn", u8"Việt Nam"));
    EXPECT_TRUE(hasMacro("vn"));
    EXPECT_FALSE(hasMacro("unknown"));

    EXPECT_EQ(typeFresh("vn "), std::string(u8"Việt Nam "));

    EXPECT_TRUE(deleteMacro("vn"));
    EXPECT_FALSE(hasMacro("vn"));
    EXPECT_EQ(typeFresh("vn "), std::string("vn "));
}

TEST(Macro_AutoCapsAndEnglishMode) {
    vUseMacro = 1;
    vAutoCapsMacro = 1;
    EXPECT_TRUE(addMacro("btw", "by the way"));

    EXPECT_EQ(typeFresh("btw "), std::string("by the way "));
    EXPECT_EQ(typeFresh("Btw "), std::string("By the way "));
    EXPECT_EQ(typeFresh("BTW "), std::string("BY THE WAY "));

    vLanguage = 0;
    vUseMacroInEnglishMode = 1;
    EXPECT_EQ(typeFresh("btw "), std::string("by the way "));
}

TEST(Macro_SerializationRoundTrip) {
    vUseMacro = 1;
    EXPECT_TRUE(addMacro("hn", u8"Hà Nội"));
    EXPECT_TRUE(addMacro("sg", u8"Sài Gòn"));

    std::vector<Byte> saved;
    getMacroSaveData(saved);
    EXPECT_TRUE(saved.size() > 2);

    // Clear and reload from serialized bytes
    initMacroMap(nullptr, 0);
    EXPECT_FALSE(hasMacro("hn"));

    initMacroMap(saved.data(), static_cast<int>(saved.size()));
    EXPECT_TRUE(hasMacro("hn"));
    EXPECT_TRUE(hasMacro("sg"));
    EXPECT_EQ(typeFresh("hn "), std::string(u8"Hà Nội "));
    EXPECT_EQ(typeFresh("sg "), std::string(u8"Sài Gòn "));
}

// ============================================================================
// 5. SmartSwitchKey Tests
// ============================================================================

TEST(SmartSwitchKey_SetGetAndSerialization) {
    initSmartSwitchKey(nullptr, 0);

    // First lookup for unknown bundle returns -1 and records currentInputMethod
    EXPECT_EQ(getAppInputMethodStatus("com.apple.Terminal", 0), -1);
    EXPECT_EQ(getAppInputMethodStatus("com.apple.Terminal", 1), 0);

    setAppInputMethodStatus("com.google.Chrome", 1);
    EXPECT_EQ(getAppInputMethodStatus("com.google.Chrome", 0), 1);

    std::vector<Byte> saved;
    getSmartSwitchKeySaveData(saved);
    EXPECT_TRUE(saved.size() > 2);

    // Reload from serialized bytes and query a different key first to bypass single-entry cache
    initSmartSwitchKey(saved.data(), static_cast<int>(saved.size()));
    EXPECT_EQ(getAppInputMethodStatus("com.apple.Terminal", 1), 0);
    EXPECT_EQ(getAppInputMethodStatus("com.google.Chrome", 0), 1);
}

TEST(SmartSwitchKey_ExclusionAndRemoval) {
    initSmartSwitchKey(nullptr, 0);
    initDefaultExcludedApps();

    std::vector<std::string> ids;
    std::vector<int> statuses;
    getAllSmartSwitchKey(ids, statuses);
    EXPECT_TRUE(ids.size() >= 4);
    for (int st : statuses) {
        EXPECT_EQ(st & 0x01, 0);
    }

    setAppInputMethodStatus("com.example.MyApp", 0);
    EXPECT_EQ(getAppInputMethodStatus("com.example.MyApp", 1), 0);
    EXPECT_TRUE(removeAppInputMethodStatus("com.example.MyApp"));
    EXPECT_FALSE(removeAppInputMethodStatus("com.example.MyApp"));
    // After removal, first query returns -1 again
    EXPECT_EQ(getAppInputMethodStatus("com.example.MyApp", 1), -1);
}

// ============================================================================
// 6. ConvertTool Tests
// ============================================================================

TEST(ConvertTool_RemoveMarkAndCaseTransforms) {
    convertToolFromCode = 0;
    convertToolToCode = 0;

    convertToolRemoveMark = true;
    convertToolToAllNonCaps = true;
    EXPECT_EQ(trimTrailingNulls(convertUtil(u8"Tiếng Việt có dấu")), std::string("tieng viet co dau"));

    convertToolToAllNonCaps = false;
    convertToolToAllCaps = true;
    EXPECT_EQ(trimTrailingNulls(convertUtil(u8"tiếng việt")), std::string("TIENG VIET"));

    convertToolRemoveMark = false;
    convertToolToAllCaps = true;
    EXPECT_EQ(trimTrailingNulls(convertUtil(u8"tiếng việt")), std::string(u8"TIẾNG VIỆT"));

    convertToolToAllCaps = false;
    convertToolToAllNonCaps = true;
    EXPECT_EQ(trimTrailingNulls(convertUtil(u8"TIẾNG VIỆT")), std::string(u8"tiếng việt"));
}

TEST(ConvertTool_CodeTableRoundTrips) {
    const std::string original = u8"tiếng việt hôm nay";

    // Unicode (0) -> Unicode Compound (3) -> Unicode (0)
    convertToolFromCode = 0;
    convertToolToCode = 3;
    std::string compound = trimTrailingNulls(convertUtil(original));
    EXPECT_TRUE(compound != original);

    convertToolFromCode = 3;
    convertToolToCode = 0;
    std::string backFromCompound = trimTrailingNulls(convertUtil(compound));
    EXPECT_EQ(backFromCompound, original);

    // Unicode (0) -> VNI Windows (2) -> Unicode (0)
    convertToolFromCode = 0;
    convertToolToCode = 2;
    std::string vni = trimTrailingNulls(convertUtil(original));
    EXPECT_TRUE(vni != original);

    convertToolFromCode = 2;
    convertToolToCode = 0;
    std::string backFromVni = trimTrailingNulls(convertUtil(vni));
    EXPECT_EQ(backFromVni, original);
}

} // namespace

int main() {
    int passed = 0;
    int failed = 0;

    for (const auto& tc : testRegistry()) {
        resetEngineDefaults();
        g_currentTestFailures = 0;
        g_failureMessages.clear();

        tc.fn();

        if (g_currentTestFailures == 0) {
            std::cout << "[PASS] " << tc.name << "\n";
            ++passed;
        } else {
            std::cout << "[FAIL] " << tc.name << "\n";
            for (const auto& msg : g_failureMessages) {
                std::cout << "       " << msg << "\n";
            }
            ++failed;
        }
    }

    std::cout << "\nSummary: " << passed << " passed, " << failed << " failed, "
              << (passed + failed) << " total.\n";
    return failed == 0 ? 0 : 1;
}
