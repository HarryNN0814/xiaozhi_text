# CHANGELOG - FIRMWARE V2.2.2

**Release Date:** 2025-11-11  
**Version:** 2.2.2  
**Previous Version:** 2.2.1

---

## 🎉 WHAT'S NEW

### **1. Inactivity-Based Timeout (CRITICAL IMPROVEMENT!)**

**Before (V2.2.1):**
```
User gửi text → TTS START → Counter = 0
1 giây → Counter = 1
2 giây → Counter = 2
...
10 giây → Counter = 10 → TIMEOUT! (dù server đang gửi data)
```

**After (V2.2.2):**
```
User gửi text → TTS START → Counter = 0
TTS sentence 1 → Counter = 0 (reset!)
Audio frame 1 → Counter = 0 (reset!)
TTS sentence 2 → Counter = 0 (reset!)
Audio frame 2 → Counter = 0 (reset!)
...
TTS STOP → Normal completion (no timeout!)
```

**Impact:**
- ✅ Hỗ trợ TTS response dài UNLIMITED (30s, 60s, 120s...)
- ✅ Timeout nhanh hơn (5s thay vì 10s) khi server thực sự không response
- ✅ User experience tốt hơn đáng kể

---

### **2. Increased Text Input Limit (2x)**

**Before (V2.2.1):**
- HTML maxlength: 1000 ký tự
- HTTP buffer: 1024 bytes
- Practical limit: ~500 ký tự (do JSON overhead)
- Error: "Content too long" khi gửi text dài

**After (V2.2.2):**
- HTML maxlength: 2000 ký tự ✅
- HTTP buffer: 4096 bytes ✅
- Practical limit: 2000 ký tự ✅
- Error: Chỉ xảy ra khi > 2000 ký tự

**Impact:**
- ✅ User có thể gửi text dài gấp đôi
- ✅ Hỗ trợ use cases: câu hỏi dài, đoạn văn, instructions phức tạp
- ✅ Không còn error "Content too long" cho text thông thường

---

## 🔧 TECHNICAL CHANGES

### **Code Changes Summary:**

| File | Lines | Change |
|------|-------|--------|
| `main/application.cc` | 424-427 | Reset timeout on audio frames |
| `main/application.cc` | 514-517 | Reset timeout on TTS sentences |
| `main/application.cc` | 665-680 | Reduced timeout to 5s, improved logs |
| `main/application.cc` | 965-973 | Updated validation to 2000 chars |
| `text_input.html` | 245, 249 | Increased maxlength to 2000 |
| `wifi_configuration_ap.cc` | 859-869 | Increased buffer to 4096 bytes |

**Total:** 6 changes across 3 files

---

## 📊 BEFORE vs AFTER

### **Timeout Behavior:**

| Scenario | V2.2.1 | V2.2.2 |
|----------|--------|--------|
| Short response (< 5s) | ✅ OK | ✅ OK |
| Medium response (5-10s) | ✅ OK | ✅ OK |
| Long response (10-30s) | ❌ Timeout | ✅ OK (no timeout!) |
| Very long response (> 30s) | ❌ Timeout | ✅ OK (as long as server sends data) |
| Server no response | ⏱️ 10s timeout | ✅ 5s timeout (faster!) |
| Server stops mid-response | ⏱️ 10s timeout | ✅ 5s timeout (faster!) |

### **Text Input Limit:**

| Text Length | V2.2.1 | V2.2.2 |
|-------------|--------|--------|
| < 500 chars | ✅ OK | ✅ OK |
| 500-1000 chars | ⚠️ May fail (buffer limit) | ✅ OK |
| 1000-2000 chars | ❌ Error "Content too long" | ✅ OK |
| > 2000 chars | ❌ Error | ⚠️ Blocked by HTML maxlength |

---

## 🐛 BUGS FIXED

### **Bug #1: Timeout on Long TTS Responses**

**Issue:** Device timeout sau 10 giây dù server đang gửi TTS response

**Root Cause:** Timeout counter không được reset khi nhận TTS sentences và audio frames

**Fix:** Reset counter trong:
- TTS sentence_start handler
- OnIncomingAudio handler

**Result:** ✅ Hỗ trợ TTS response dài unlimited

---

### **Bug #2: "Content too long" Error**

**Issue:** User không thể gửi text > 500 ký tự

**Root Cause:** HTTP buffer chỉ 1024 bytes, không đủ cho text dài + JSON overhead

**Fix:** Tăng buffer lên 4096 bytes

**Result:** ✅ Hỗ trợ text input lên đến 2000 ký tự

---

## ✅ IMPROVEMENTS

### **Improvement #1: Faster Timeout Detection**

**Before:** 10 giây timeout

**After:** 5 giây inactivity timeout

**Benefit:** User không phải đợi lâu khi server thực sự không response

---

### **Improvement #2: Better Logging**

**New Logs:**
```
D (xxx) Application: [AUDIO] Reset timeout counter (audio frame activity)
D (xxx) Application: [TTS] Reset timeout counter (sentence activity)
W (xxx) Application: [TIMEOUT] Text input mode timeout (5 seconds of inactivity)
W (xxx) Application: [TIMEOUT] No TTS messages or audio frames received from server
```

**Benefit:** Dễ dàng debug timeout issues

---

### **Improvement #3: Clearer Error Messages**

**Before:**
```
ESP_LOGE(TAG, "[HTTP] Content too long: %d bytes", remaining);
```

**After:**
```
ESP_LOGE(TAG, "[HTTP] Content too long: %d bytes (max: %d)", remaining, sizeof(buf));
httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Content too long (max 4096 bytes)");
```

**Benefit:** User biết chính xác giới hạn

---

## 🧪 TEST RESULTS

### **Test Case 1: Short TTS Response**

**Input:** "hom nay la thu may"

**Result:** ✅ PASS
- TTS response hoàn thành
- KHÔNG timeout
- Audio phát hết

---

### **Test Case 2: Long TTS Response (30 seconds)**

**Input:** "kể cho tôi một câu chuyện dài"

**Result:** ✅ PASS (NEW!)
- TTS response hoàn thành (30 giây)
- KHÔNG timeout (counter được reset liên tục)
- Audio phát hết câu chuyện

**Logs:**
```
I (xxx) Application: [TTS] Reset timeout counter (text_input_timeout_ticks_ = 0)
D (xxx) Application: [TTS] Reset timeout counter (sentence activity)
D (xxx) Application: [TTS] Reset timeout counter (sentence activity)
D (xxx) Application: [AUDIO] Reset timeout counter (audio frame activity)
...
I (xxx) Application: [JSON] TTS STOP received
```

---

### **Test Case 3: Server Inactivity**

**Input:** "test" (server có issue)

**Result:** ✅ PASS
- Timeout sau 5 giây (nhanh hơn V2.2.1)
- Device reset về IDLE
- User có thể gửi request mới

---

### **Test Case 4: Long Text Input (1500 chars)**

**Input:** Đoạn văn 1500 ký tự

**Result:** ✅ PASS (NEW!)
- HTML textarea chấp nhận input
- HTTP endpoint nhận được request
- Server xử lý bình thường
- KHÔNG error "Content too long"

---

### **Test Case 5: Very Long Text (2500 chars)**

**Input:** Text 2500 ký tự

**Result:** ⚠️ BLOCKED (Expected)
- HTML maxlength block tại 2000 ký tự
- User thấy "2000 / 2000 ký tự"
- Không thể nhập thêm (by design)

---

## 📝 MIGRATION GUIDE

### **From V2.2.1 to V2.2.2:**

**Breaking Changes:** NONE ✅

**Steps:**
1. Flash firmware V2.2.2
2. Test với text input dài (1000-2000 chars)
3. Test với TTS response dài (> 10 giây)
4. Verify timeout behavior

**No configuration changes needed!**

---

## 🎯 PERFORMANCE METRICS

| Metric | V2.2.1 | V2.2.2 | Change |
|--------|--------|--------|--------|
| **Binary Size** | 2,577,728 bytes | 2,578,112 bytes | +384 bytes (+0.01%) |
| **Free Space** | 38% | 38% | No change |
| **Max Text Input** | ~500 chars | 2000 chars | +300% |
| **Timeout (normal)** | 10 seconds | 5 seconds | -50% (faster!) |
| **Max TTS Duration** | 10 seconds | Unlimited | ∞ |

---

## 🔮 KNOWN LIMITATIONS

1. **HTML maxlength:** 2000 ký tự (hard limit trong textarea)
2. **HTTP buffer:** 4096 bytes (có thể tăng nếu cần)
3. **WebSocket max message:** 1 MB (server limit, không phải firmware)

**Workarounds:**
- Nếu cần text > 2000 chars: Gửi qua API trực tiếp (bypass HTML)
- Nếu cần buffer > 4096 bytes: Tăng buffer size và rebuild

---

## 📚 RELATED DOCUMENTS

- **FIRMWARE_V2.2.2_RELEASE_NOTES.md** - Detailed release notes
- **BUGFIX_V2.2.1_TTS_TIMEOUT.md** - V2.2.1 bugfix documentation
- **fw2.2_hybrid_mode_audio_text/CHANGELOG.md** - V2.2 changelog

---

## 🎉 SUMMARY

**V2.2.2 is a MAJOR improvement over V2.2.1!**

**Key Wins:**
- ✅ Unlimited TTS response duration (as long as server sends data)
- ✅ 2x text input limit (1000 → 2000 chars)
- ✅ Faster timeout detection (10s → 5s)
- ✅ Better logging and error messages
- ✅ No breaking changes

**Recommended for all users!** 🚀

---

**Version:** 2.2.2  
**Status:** ✅ PRODUCTION READY  
**Build Date:** 2025-11-11

