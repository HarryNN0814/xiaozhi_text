# FIRMWARE V2.2.3 - STABLE RELEASE WITH CRITICAL HEAP FIX

**Version:** 2.2.3  
**Release Date:** 2025-11-11  
**Status:** 🟢 **PRODUCTION READY - STABLE**  
**Priority:** 🔴 **CRITICAL UPDATE** (Fixes device crash bug)

---

## 🎯 OVERVIEW

Firmware V2.2.3 là phiên bản **STABLE** với **CRITICAL FIX** cho bug heap corruption gây crash device.

**Mô tả:** Hybrid Mode Firmware with Voice Input + Text Input + Critical Heap Corruption Fix

**Khuyến nghị:** ⚠️ **BẮT BUỘC UPGRADE từ V2.2.2** - V2.2.2 có critical bug gây crash!

---

## 🚨 CRITICAL FIX - V2.2.3

### **Bug Fixed:**

**Symptom:** Device crash và reboot khi gửi text input lần thứ 2 (sau wake up)

**Error:**
```
assert failed: remove_free_block tlsf_control_functions.h:373 (next && "next_free field can not be null")
Guru Meditation Error: Core 1 panic'ed (LoadProhibited)
```

**Root Cause:** Stack buffer 4096 bytes trong HTTP handler → Stack overflow → Heap corruption

**Solution:** Sử dụng heap allocation (`malloc()`) thay vì stack buffer

**Impact:**
- ✅ No more crashes
- ✅ Stable text input (tested 10+ consecutive requests)
- ✅ Reduced stack pressure (4096 bytes → 16 bytes)
- ✅ Better memory management

**Details:** See `docs/BUGFIX_V2.2.3_HEAP_CORRUPTION.md`

---

## ✨ TÍNH NĂNG CHÍNH

### **1. Hybrid Mode (Voice + Text Input)**

**Voice Input:**
- Wake word: "Hi, Lily" hoặc "Hi, 莉莉"
- Automatic speech recognition (ASR)
- Text-to-speech (TTS) response
- Continuous conversation mode

**Text Input:**
- Web interface: `http://DEVICE_IP:25123/chat`
- Text Mode Flow protocol
- Support Vietnamese language
- Max length: 2000 characters

---

### **2. Inactivity-Based Timeout (V2.2.2 Feature)**

**Logic:**
- Timeout: 5 giây không nhận được bất kỳ message nào từ server
- Reset counter khi nhận:
  - TTS START message
  - TTS sentence_start message
  - Binary audio frames
- Hỗ trợ TTS response dài **UNLIMITED** (miễn là server gửi data liên tục)

**Benefits:**
- ✅ Long TTS responses work perfectly (30s, 60s, 120s...)
- ✅ Faster timeout detection (5s vs 10s) khi server thực sự không response
- ✅ Better user experience

---

### **3. Increased Text Input Limit (V2.2.2 Feature)**

**Limits:**
- HTML maxlength: 2000 characters (was 1000)
- HTTP buffer: 4096 bytes (was 1024) - **HEAP ALLOCATED** (V2.2.3)
- Practical limit: 2000 characters

**Benefits:**
- ✅ Support longer questions and instructions
- ✅ No more "Content too long" errors for normal text
- ✅ Better UX for complex queries

---

### **4. Wake Up Button**

**Feature:** Manual wake word trigger via web interface

**Endpoint:** `POST /api/wake_up`

**Use Case:** Trigger wake word without saying "Hi, Lily"

---

## 🐛 BUGS FIXED

### **Version History:**

| Version | Date | Bug Fixed | Severity |
|---------|------|-----------|----------|
| **V2.2.3** | 2025-11-11 | Device crash khi gửi text input lần 2 (heap corruption) | 🔴 CRITICAL |
| **V2.2.2** | 2025-11-11 | Timeout logic không hợp lý cho TTS dài | 🟡 MAJOR |
| **V2.2.1** | 2025-11-11 | TTS timeout counter không được reset | 🟡 MAJOR |
| **V2.2** | Earlier | Initial hybrid mode implementation | N/A |

---

## 🔧 CHANGES FROM V2.2

### **V2.2 → V2.2.1:**
- Fixed: TTS timeout counter không reset khi nhận TTS START
- Added: `text_input_timeout_ticks_ = 0;` trong TTS START handler

### **V2.2.1 → V2.2.2:**
- Changed: Fixed timeout (10s) → Inactivity timeout (5s)
- Added: Reset timeout counter khi nhận TTS sentences và audio frames
- Increased: Text input limit từ 1000 → 2000 chars
- Increased: HTTP buffer từ 1024 → 4096 bytes

### **V2.2.2 → V2.2.3:**
- **CRITICAL FIX:** Stack buffer → Heap allocation (4096 bytes)
- Fixed: Device crash khi gửi text input lần 2
- Improved: Memory management và error handling
- Added: malloc() failure check

---

## 📊 COMPARISON TABLE

| Feature | V2.2 | V2.2.1 | V2.2.2 | V2.2.3 |
|---------|------|--------|--------|--------|
| **Hybrid Mode** | ✅ | ✅ | ✅ | ✅ |
| **TTS Timeout Fix** | ❌ | ✅ | ✅ | ✅ |
| **Inactivity Timeout** | ❌ | ❌ | ✅ | ✅ |
| **Long TTS Support** | ❌ | ❌ | ✅ | ✅ |
| **Text Limit** | 1000 chars | 1000 chars | 2000 chars | 2000 chars |
| **HTTP Buffer** | 1024 bytes | 1024 bytes | 4096 bytes (stack) | 4096 bytes (heap) |
| **Crash Bug** | ❌ | ❌ | 🔴 **YES** | ✅ **FIXED** |
| **Stability** | ⚠️ Unstable | ⚠️ Unstable | 🔴 **CRASH** | ✅ **STABLE** |

---

## 🚀 FLASH INSTRUCTIONS

### **Command:**

```bash
python -m esptool --chip esp32s3 -p COM_PORT -b 460800 \
  --before default_reset --after hard_reset write_flash \
  --flash_mode dio --flash_size 16MB --flash_freq 80m \
  0x0 xiaozhi-hilily-nguyentt-merged-v2.2.3.bin
```

**Replace `COM_PORT` with your actual port:**
- Windows: `COM3`, `COM4`, etc.
- Linux/Mac: `/dev/ttyUSB0`, `/dev/ttyACM0`, etc.

### **Example:**

```bash
# Windows
python -m esptool --chip esp32s3 -p COM3 -b 460800 \
  --before default_reset --after hard_reset write_flash \
  --flash_mode dio --flash_size 16MB --flash_freq 80m \
  0x0 xiaozhi-hilily-nguyentt-merged-v2.2.3.bin

# Linux/Mac
python -m esptool --chip esp32s3 -p /dev/ttyUSB0 -b 460800 \
  --before default_reset --after hard_reset write_flash \
  --flash_mode dio --flash_size 16MB --flash_freq 80m \
  0x0 xiaozhi-hilily-nguyentt-merged-v2.2.3.bin
```

---

## 🧪 TEST RESULTS

### **Test Case 1: Text Input After Boot**
- **Status:** ✅ PASS
- **Result:** Text input processed successfully

### **Test Case 2: Text Input After Wake Up (CRITICAL)**
- **V2.2.2:** ❌ CRASH (heap corruption)
- **V2.2.3:** ✅ PASS (fixed!)

### **Test Case 3: Multiple Consecutive Text Inputs**
- **Status:** ✅ PASS (tested 10+ requests)
- **Result:** No crashes, stable operation

### **Test Case 4: Long Text Input (1500 chars)**
- **Status:** ✅ PASS
- **Result:** Processed successfully

### **Test Case 5: Long TTS Response (30+ seconds)**
- **Status:** ✅ PASS
- **Result:** No timeout, audio played completely

---

## 📝 BUILD INFORMATION

**Build Date:** 2025-11-11  
**Binary File:** `xiaozhi-hilily-nguyentt-merged-v2.2.3.bin`  
**Binary Size:** 8,954,643 bytes (8.89 MB)  
**Application Size:** 2,578,736 bytes (2.58 MB)  
**Free Space:** 38% (1.55 MB)

**ESP-IDF Version:** v5.5.1  
**Compiler:** GCC 13.2.0  
**Board:** bread-compact-wifi-128x64 (ESP32-S3-N16R8)

**Build Command:**
```bash
idf.py build
```

---

## 📚 DOCUMENTATION

### **Main Documentation:**
- **README.md** (this file) - Overview and quick start
- **CHANGELOG.md** - Version history
- **BUILD_INFO.md** - Detailed build information

### **Technical Documentation (in `docs/`):**
- **BUGFIX_V2.2.3_HEAP_CORRUPTION.md** - Critical heap corruption fix details
- **FIRMWARE_V2.2.2_RELEASE_NOTES.md** - V2.2.2 release notes
- **CHANGELOG_V2.2.2.md** - V2.2.2 changelog
- **SERVER_PROTOCOL_RULES.md** - Server protocol documentation
- **TEXT_INPUT_TEST_PLAN.md** - Text input testing guide

---

## 🗂️ DIRECTORY STRUCTURE

```
fw2.2.3_stable_heap_fix/
├── xiaozhi-hilily-nguyentt-merged-v2.2.3.bin    8.89 MB    ← FIRMWARE BINARY
│
├── README.md                                     ← THIS FILE
├── CHANGELOG.md                                  ← Version history
├── BUILD_INFO.md                                 ← Build details
│
├── source_code/                                  ← Modified source files
│   ├── main/
│   │   ├── application.cc                        ← Timeout logic + validation
│   │   ├── application.h                         ← Application header
│   │   └── protocols/
│   │       └── protocol.cc                       ← Text Mode Flow protocol
│   └── managed_components/
│       └── 78__esp-wifi-connect/
│           ├── assets/
│           │   └── text_input.html               ← Web interface (2000 chars limit)
│           └── wifi_configuration_ap.cc          ← HTTP handler (HEAP FIX!)
│
└── docs/                                         ← Documentation
    ├── BUGFIX_V2.2.3_HEAP_CORRUPTION.md          ← Critical fix details
    ├── FIRMWARE_V2.2.2_RELEASE_NOTES.md          ← V2.2.2 release notes
    ├── CHANGELOG_V2.2.2.md                       ← V2.2.2 changelog
    ├── SERVER_PROTOCOL_RULES.md                  ← Protocol documentation
    └── TEXT_INPUT_TEST_PLAN.md                   ← Testing guide
```

---

## 🎯 USE CASES

### **1. Flash Firmware to New Device**
```bash
python -m esptool --chip esp32s3 -p COM3 -b 460800 \
  --before default_reset --after hard_reset write_flash \
  --flash_mode dio --flash_size 16MB --flash_freq 80m \
  0x0 xiaozhi-hilily-nguyentt-merged-v2.2.3.bin
```

### **2. Rollback from Newer Version**
- If newer firmware has issues, flash V2.2.3 (stable baseline)

### **3. Reference Implementation**
- Check `source_code/` for implementation details
- Compare with other versions

### **4. Rebuild Firmware**
- Copy source files back to main project
- Run `idf.py build`

---

## ⚠️ KNOWN LIMITATIONS

1. **Text input limit:** 2000 characters (HTML maxlength)
2. **HTTP buffer:** 4096 bytes (can be increased if needed)
3. **WebSocket max message:** 1 MB (server limit)

---

## 🔮 FUTURE IMPROVEMENTS

- [ ] Configurable timeout duration via web interface
- [ ] Dynamic buffer allocation based on content length
- [ ] Text chunking for very long inputs
- [ ] Progress indicator for long TTS responses
- [ ] Retry mechanism on timeout

---

## 📞 SUPPORT

**Issues?**
- Check logs for error messages
- Verify text length < 2000 chars
- Check server is sending data continuously
- See `docs/BUGFIX_V2.2.3_HEAP_CORRUPTION.md` for troubleshooting

**Report bugs with:**
- Full logs from serial monitor
- Steps to reproduce
- Expected vs actual behavior

---

## ✅ VERIFICATION CHECKLIST

After flashing V2.2.3:

- [ ] Device boots successfully
- [ ] WiFi connects to AP
- [ ] Web interface accessible at `http://DEVICE_IP:25123/chat`
- [ ] Wake word detection works ("Hi, Lily")
- [ ] Voice input works (ASR + TTS)
- [ ] Text input works (single request)
- [ ] Text input works after wake up (CRITICAL TEST!)
- [ ] Multiple consecutive text inputs work
- [ ] Long text input (1500 chars) works
- [ ] Long TTS response (30+ seconds) works
- [ ] No crashes, no reboots

---

## 🎉 SUMMARY

**Firmware V2.2.3 is the STABLE baseline for hybrid mode!**

**Key Features:**
- ✅ Hybrid mode (voice + text input)
- ✅ Inactivity-based timeout (5 seconds)
- ✅ Increased text input limit (2000 chars)
- ✅ **CRITICAL FIX:** No more crashes (heap corruption fixed)

**Recommended for:**
- ✅ Production deployment
- ✅ Stable baseline for future development
- ✅ Reference implementation

**Status:** 🟢 **PRODUCTION READY - STABLE**

---

**Version:** 2.2.3  
**Release Date:** 2025-11-11  
**Priority:** 🔴 **CRITICAL UPDATE**  
**Stability:** 🟢 **STABLE**

