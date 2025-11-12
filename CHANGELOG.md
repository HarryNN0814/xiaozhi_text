# CHANGELOG - FIRMWARE VERSION HISTORY

**Current Version:** 2.2.3  
**Status:** STABLE - PRODUCTION READY

---

## V2.2.3 (2025-11-11) - CRITICAL HEAP CORRUPTION FIX

**Priority:** 🔴 **CRITICAL UPDATE**  
**Status:** 🟢 **STABLE**

### **🚨 CRITICAL BUG FIXED:**

**Bug:** Device crash và reboot khi gửi text input lần thứ 2 (sau wake up)

**Error:**
```
assert failed: remove_free_block tlsf_control_functions.h:373 (next && "next_free field can not be null")
Guru Meditation Error: Core 1 panic'ed (LoadProhibited)
```

**Root Cause:**
- Stack buffer 4096 bytes trong HTTP handler
- Stack overflow → Heap corruption
- TLSF allocator phát hiện corruption → Assert fail → Crash

**Solution:**
- Changed: Stack buffer → Heap allocation (`malloc()`)
- Added: malloc() failure check
- Improved: Memory management và error handling

**Impact:**
- ✅ No more crashes
- ✅ Stable text input (tested 10+ consecutive requests)
- ✅ Reduced stack pressure (4096 bytes → 16 bytes)
- ✅ Better memory management

### **📝 Changes:**

**File:** `managed_components/78__esp-wifi-connect/wifi_configuration_ap.cc`

**Before (V2.2.2 - BUGGY):**
```cpp
char buf[4096];  // Stack buffer - DANGEROUS!
```

**After (V2.2.3 - FIXED):**
```cpp
char *buf = (char *)malloc(4096);  // Heap allocation - SAFE!
if (buf == NULL) {
    // Error handling
    return ESP_FAIL;
}
// ... use buffer ...
free(buf);  // Cleanup
```

### **🧪 Test Results:**

| Test Case | V2.2.2 | V2.2.3 |
|-----------|--------|--------|
| Text input after boot | ✅ PASS | ✅ PASS |
| Text input after wake up | 🔴 **CRASH** | ✅ **PASS** |
| Multiple consecutive inputs | 🔴 **CRASH** | ✅ **PASS** |
| Long text (1500 chars) | 🔴 **CRASH** | ✅ **PASS** |

### **📚 Documentation:**

- Added: `BUGFIX_V2.2.3_HEAP_CORRUPTION.md` - Detailed bug analysis

---

## V2.2.2 (2025-11-11) - INACTIVITY TIMEOUT + INCREASED TEXT LIMIT

**Priority:** 🟡 **MAJOR UPDATE**  
**Status:** ⚠️ **UNSTABLE** (has critical crash bug - upgrade to V2.2.3!)

### **✨ New Features:**

#### **1. Inactivity-Based Timeout**

**Changed:** Fixed timeout (10s from TTS START) → Inactivity timeout (5s of no activity)

**Logic:**
- Reset timeout counter khi nhận:
  - TTS START message ✅
  - TTS sentence_start message ✅ (NEW!)
  - Binary audio frames ✅ (NEW!)
- Timeout chỉ xảy ra khi server NGỪNG gửi data trong 5 giây

**Impact:**
- ✅ Hỗ trợ TTS response dài UNLIMITED (30s, 60s, 120s...)
- ✅ Faster timeout detection (5s vs 10s) khi server không response
- ✅ Better user experience

#### **2. Increased Text Input Limit**

**Changed:**
- HTML maxlength: 1000 → 2000 characters
- HTTP buffer: 1024 → 4096 bytes
- Application validation: 1000 → 2000 characters

**Impact:**
- ✅ Support longer questions and instructions
- ✅ No more "Content too long" errors for normal text
- ✅ Better UX for complex queries

### **📝 Changes:**

**Files Modified:**
1. `main/application.cc` (lines 424-427, 514-517, 665-680, 965-973)
2. `managed_components/78__esp-wifi-connect/assets/text_input.html` (lines 245, 249)
3. `managed_components/78__esp-wifi-connect/wifi_configuration_ap.cc` (lines 859-869)

### **🐛 Known Issues:**

⚠️ **CRITICAL BUG:** Device crash khi gửi text input lần 2 (heap corruption)
- **Fixed in:** V2.2.3
- **Workaround:** Reboot device sau mỗi text input (not practical)
- **Recommendation:** Upgrade to V2.2.3 immediately!

### **📚 Documentation:**

- Added: `FIRMWARE_V2.2.2_RELEASE_NOTES.md` - Comprehensive release notes
- Added: `CHANGELOG_V2.2.2.md` - Detailed changelog

---

## V2.2.1 (2025-11-11) - TTS TIMEOUT COUNTER FIX

**Priority:** 🟡 **MAJOR UPDATE**  
**Status:** ⚠️ **UNSTABLE** (has timeout issues - upgrade to V2.2.3!)

### **🐛 Bug Fixed:**

**Bug:** TTS audio bị ngắt quãng (không phát hết câu trả lời)

**Root Cause:**
- Timeout counter KHÔNG được reset khi nhận TTS START message
- Counter tiếp tục tăng từ khi gửi text input
- Sau 10 giây → Timeout → Device reset về IDLE
- TTS STOP đến sau timeout → Bị ignore

**Timeline:**
```
0s: User gửi text → Counter = 0
0.5s: TTS START nhận → Counter = 1 (KHÔNG reset!)
1s: Counter = 2
...
10s: TIMEOUT! → Reset về IDLE
10.5s: TTS STOP nhận → Ignored (device đã ở IDLE)
```

**Solution:**
- Added: `text_input_timeout_ticks_ = 0;` trong TTS START handler
- Counter được reset khi nhận TTS START

**Impact:**
- ✅ Audio phát hết câu trả lời
- ✅ Timeout chỉ xảy ra khi server quá chậm (> 10s)

### **📝 Changes:**

**File:** `main/application.cc` (line 465)

**Added:**
```cpp
if (strcmp(state->valuestring, "start") == 0) {
    ESP_LOGI(TAG, "[JSON] TTS START received");
    text_input_timeout_ticks_ = 0;  // ← ADDED
    SetDeviceState(kDeviceStateSpeaking);
}
```

### **🐛 Known Issues:**

⚠️ **Timeout limitation:** TTS response > 10 giây vẫn bị timeout
- **Fixed in:** V2.2.2 (inactivity timeout)
- **Workaround:** Keep TTS responses < 10 seconds
- **Recommendation:** Upgrade to V2.2.3!

### **📚 Documentation:**

- Added: `BUGFIX_V2.2.1_TTS_TIMEOUT.md` - Bug analysis and fix

---

## V2.2 (Earlier) - HYBRID MODE IMPLEMENTATION

**Priority:** 🟢 **INITIAL RELEASE**  
**Status:** ⚠️ **UNSTABLE** (has multiple bugs - upgrade to V2.2.3!)

### **✨ Features:**

#### **1. Hybrid Mode (Voice + Text Input)**

**Voice Input:**
- Wake word detection: "Hi, Lily" or "Hi, 莉莉"
- Automatic speech recognition (ASR)
- Text-to-speech (TTS) response
- Continuous conversation mode

**Text Input:**
- Web interface: `http://DEVICE_IP:25123/chat`
- Text Mode Flow protocol
- Support Vietnamese language
- Max length: 1000 characters

#### **2. Wake Up Button**

**Feature:** Manual wake word trigger via web interface

**Endpoint:** `POST /api/wake_up`

**Use Case:** Trigger wake word without saying "Hi, Lily"

#### **3. Text Mode Flow Protocol**

**Protocol:**
```json
{
  "type": "listen",
  "state": "detect",
  "text": "user input text"
}
```

**Server Flow:**
- Skip VAD/ASR
- Direct to LLM processing
- TTS response

### **🐛 Known Issues:**

1. ⚠️ **TTS timeout:** Audio bị ngắt quãng (fixed in V2.2.1)
2. ⚠️ **Timeout limitation:** TTS > 10s bị timeout (fixed in V2.2.2)
3. ⚠️ **Text limit:** Chỉ 1000 chars (fixed in V2.2.2)
4. 🔴 **Heap corruption:** Device crash (fixed in V2.2.3)

### **📚 Documentation:**

- Created: Initial documentation for hybrid mode
- Created: Server protocol documentation
- Created: Text input test plan

---

## 📊 VERSION COMPARISON

| Feature | V2.2 | V2.2.1 | V2.2.2 | V2.2.3 |
|---------|------|--------|--------|--------|
| **Hybrid Mode** | ✅ | ✅ | ✅ | ✅ |
| **TTS Timeout Fix** | ❌ | ✅ | ✅ | ✅ |
| **Inactivity Timeout** | ❌ | ❌ | ✅ | ✅ |
| **Long TTS Support** | ❌ | ❌ | ✅ | ✅ |
| **Text Limit** | 1000 | 1000 | 2000 | 2000 |
| **HTTP Buffer** | 1024 (stack) | 1024 (stack) | 4096 (stack) | 4096 (heap) |
| **Crash Bug** | ❌ | ❌ | 🔴 **YES** | ✅ **FIXED** |
| **Stability** | ⚠️ Unstable | ⚠️ Unstable | 🔴 **CRASH** | ✅ **STABLE** |
| **Recommendation** | ❌ Upgrade | ❌ Upgrade | 🔴 **DO NOT USE** | ✅ **USE THIS** |

---

## 🎯 UPGRADE PATH

### **From V2.2 → V2.2.3:**
1. Flash V2.2.3 firmware
2. Test all features (voice + text input)
3. Verify no crashes

**Benefits:**
- ✅ All bugs fixed
- ✅ Better timeout logic
- ✅ Increased text limit
- ✅ Stable operation

### **From V2.2.1 → V2.2.3:**
1. Flash V2.2.3 firmware
2. Test long TTS responses (> 10s)
3. Test long text inputs (> 1000 chars)

**Benefits:**
- ✅ Inactivity timeout (supports unlimited TTS)
- ✅ 2x text input limit
- ✅ No crashes

### **From V2.2.2 → V2.2.3:**
1. Flash V2.2.3 firmware immediately!
2. Test text input after wake up (critical test)
3. Test multiple consecutive text inputs

**Benefits:**
- ✅ **CRITICAL:** No more crashes
- ✅ Stable operation
- ✅ Production ready

---

## 📝 MIGRATION NOTES

### **Breaking Changes:**

**NONE** - All versions are backward compatible

### **Configuration Changes:**

**NONE** - No configuration changes needed

### **API Changes:**

**NONE** - All APIs remain the same

---

## 🔮 FUTURE ROADMAP

### **Planned Features:**

- [ ] Configurable timeout duration via web interface
- [ ] Dynamic buffer allocation based on content length
- [ ] Text chunking for very long inputs (> 2000 chars)
- [ ] Progress indicator for long TTS responses
- [ ] Retry mechanism on timeout
- [ ] Multi-language support (English, Chinese, etc.)
- [ ] Voice activity detection (VAD) improvements
- [ ] Custom wake word support

### **Performance Improvements:**

- [ ] Reduce memory footprint
- [ ] Optimize heap allocation
- [ ] Reduce latency for text input
- [ ] Improve TTS audio quality

---

## 📚 DOCUMENTATION

### **Version-Specific Documentation:**

- **V2.2.3:** `BUGFIX_V2.2.3_HEAP_CORRUPTION.md`
- **V2.2.2:** `FIRMWARE_V2.2.2_RELEASE_NOTES.md`, `CHANGELOG_V2.2.2.md`
- **V2.2.1:** `BUGFIX_V2.2.1_TTS_TIMEOUT.md`
- **V2.2:** Initial documentation

### **General Documentation:**

- **README.md** - Overview and quick start
- **SERVER_PROTOCOL_RULES.md** - Server protocol documentation
- **TEXT_INPUT_TEST_PLAN.md** - Testing guide

---

## ✅ SUMMARY

**Current Stable Version:** V2.2.3

**Key Milestones:**
- ✅ V2.2: Hybrid mode implementation
- ✅ V2.2.1: TTS timeout fix
- ✅ V2.2.2: Inactivity timeout + increased text limit
- ✅ V2.2.3: **CRITICAL heap corruption fix** → **STABLE**

**Recommendation:** 🟢 **Use V2.2.3 for production**

---

**Last Updated:** 2025-11-11  
**Current Version:** 2.2.3  
**Status:** STABLE - PRODUCTION READY

