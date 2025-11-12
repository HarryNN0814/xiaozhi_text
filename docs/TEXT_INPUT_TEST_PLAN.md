# TEXT INPUT TEST PLAN - FIRMWARE V2.2

**Firmware version:** xiaozhi-hilily-nguyentt-merged.bin (8.89 MB)
**Build date:** 2025-11-11
**Changes:** Fixed manual wake word + text input timeout + improved logging + **TEXT MODE FLOW**

---

## 🔧 FIXES IMPLEMENTED

### **Fix #1: Manual Wake Word Button**

**Problem:** `OnWakeWordDetected()` chỉ hoạt động khi `device_state_ == kDeviceStateIdle`. Sau text input, device ở LISTENING state → Click "Wake Up" không làm gì.

**Solution:** Reset device về IDLE trước khi gọi `OnWakeWordDetected()`:

```cpp
// main/application.cc:1003-1025
void Application::TriggerManualWakeWord() {
    // Check if device is NOT in IDLE state
    if (device_state_ != kDeviceStateIdle) {
        // Stop audio processing
        audio_service_.EnableVoiceProcessing(false);
        // Reset text input mode flag
        is_text_input_mode_ = false;
        // Set device state to IDLE
        SetDeviceState(kDeviceStateIdle);
    }
    
    // Call OnWakeWordDetected()
    OnWakeWordDetected();
}
```

**Expected behavior:**
- Click "Wake Up" từ bất kỳ state nào → Device reset về IDLE → Wake word flow bắt đầu
- Logs sẽ có: "Device is NOT in IDLE state, resetting to IDLE first..."

---

### **Fix #2: Text Input Timeout**

**Problem:** Nếu server không response sau text input → Device stuck ở LISTENING state với `is_text_input_mode_ = TRUE` → Không thể tương tác tiếp.

**Solution:** Thêm timeout 10 giây, tự động reset về IDLE nếu không có response:

```cpp
// main/application.h:89
int text_input_timeout_ticks_ = 0;  // Timeout counter

// main/application.cc:644-669
if (is_text_input_mode_) {
    text_input_timeout_ticks_++;
    if (text_input_timeout_ticks_ >= 10) {
        ESP_LOGW(TAG, "[TIMEOUT] Text input mode timeout (10 seconds)");
        is_text_input_mode_ = false;
        text_input_timeout_ticks_ = 0;
        SetDeviceState(kDeviceStateIdle);
    }
}
```

**Expected behavior:**
- Gửi text input → Không có response sau 10 giây → Device tự động reset về IDLE
- Logs sẽ có: "[TIMEOUT] Text input mode timeout (10 seconds), no response from server"

---

### **Fix #3: Improved WebSocket Logging**

**Problem:** Không biết server có nhận được messages không.

**Solution:** Thêm logs cho tất cả WebSocket messages:

```cpp
// main/protocols/protocol.cc
ESP_LOGI(TAG, "[WS SEND] Wake word detect: {...}");
ESP_LOGI(TAG, "[WS SEND] Start listening: {...}");
ESP_LOGI(TAG, "[WS SEND] Stop listening: {...}");
```

**Expected behavior:**
- Mọi message gửi đến server đều được log với prefix `[WS SEND]`
- Dễ dàng debug protocol flow

---

### **Fix #4: Text Mode Flow (CRITICAL!)** ⚠️

**Problem phát hiện từ logs và tài liệu server:**
- Firmware cũ gửi: `{"type":"stt","text":"..."}`
- Server KHÔNG response → Timeout sau 10 giây
- Theo tài liệu server, **Text Mode Flow** cần gửi: `{"type":"listen","state":"detect","text":"..."}`

**Solution:** Sử dụng đúng Text Mode Flow theo server documentation:

```cpp
// OLD (WRONG):
std::string stt_msg = "{\"session_id\":\"xxx\",\"type\":\"stt\",\"text\":\"...\"}";

// NEW (CORRECT):
std::string text_msg = "{\"session_id\":\"xxx\",\"type\":\"listen\",\"state\":\"detect\",\"text\":\"...\"}";
```

**Server Text Mode Flow:**
```
Client                          Server
├─── Listen (text) ────────────>│  {"type":"listen","state":"detect","text":"..."}
│                               │ (Skip VAD/ASR)
│                               │ → LLM Processing
│<──── STT Message ─────────────┤  Server echo lại text
│<──── TTS Start ───────────────┤
│<──── TTS Sentence ────────────┤
│<──── Binary Audio ────────────┤
│<──── TTS Stop ────────────────┤
```

**Expected behavior:**
- ✅ Server nhận text input qua listen message
- ✅ Server skip VAD/ASR (không cần audio frames)
- ✅ Server xử lý text bằng LLM
- ✅ Server gửi TTS response (text hoặc audio)
- ✅ KHÔNG timeout!

---

## 📋 TEST CASES

### **Test Case 1: Text Input Without Wake Up (Text-Only Mode)**

**Objective:** Verify text-only input works và server gửi response (text hoặc audio).

**Steps:**
1. Device ở IDLE state (sau boot hoặc sau TTS stop)
2. Mở chat page: `http://[device_ip]:25123/chat`
3. Type text: "hom nay la thu may"
4. Click "Send"
5. Observe logs và device behavior

**Expected logs:**
```
I (xxx) Application: ========== TEXT INPUT RECEIVED ==========
I (xxx) Application: [TEXT INPUT] Text: hom nay la thu may
I (xxx) Application: [TEXT INPUT] Current device state: 0 (idle)
I (xxx) Application: [TEXT INPUT] Calling protocol_->SendTextMessage()...
I (xxx) Protocol: [PROTOCOL] ========== SendTextMessage() START ==========
I (xxx) Protocol: [PROTOCOL] Checking if device is listening for voice...
I (xxx) Protocol: [PROTOCOL] Device is NOT listening for voice, can send text directly
I (xxx) Protocol: [PROTOCOL] Sending TEXT INPUT message (Text Mode Flow)
I (xxx) Protocol: [PROTOCOL] Text message: {"session_id":"xxx","type":"listen","state":"detect","text":"hom nay la thu may"}
I (xxx) Protocol: [WS SEND] Text input: {"session_id":"xxx","type":"listen","state":"detect","text":"hom nay la thu may"}
I (xxx) Application: [TEXT INPUT] Setting is_text_input_mode_ = true
I (xxx) Application: [TEXT INPUT] Timeout: 10 seconds (will auto-reset to IDLE if no response)
I (xxx) Application: STATE: listening
I (xxx) Application: [STATE] *** TEXT INPUT MODE: Skipping audio processing ***
I (xxx) Application: [STATE] Waiting for server response (TTS)...

// Server response (SHOULD WORK NOW!):
I (xxx) Application: [JSON] Received JSON message, type: stt
I (xxx) Application: >> hom nay la thu may  ← Server echo
I (xxx) Application: [JSON] Received JSON message, type: tts
I (xxx) Application: [JSON] TTS message, state: start
I (xxx) Application: STATE: speaking
I (xxx) Application: << Hôm nay là thứ hai
I (xxx) Application: [JSON] TTS STOP received
I (xxx) Application: [TTS] Text input response finished, returning to idle
I (xxx) Application: STATE: idle

// OR timeout (if server still not responding):
I (xxx) Application: [TIMEOUT] Text input mode timeout (10 seconds), no response from server
I (xxx) Application: [TIMEOUT] Resetting to IDLE state
I (xxx) Application: STATE: idle
```

**Expected behavior:**
- ✅ Device gửi STT message
- ✅ Device chuyển sang LISTENING state với text input mode
- ✅ KHÔNG gửi audio frames (logs không có "Starting audio processing")
- ✅ Server response với TTS (text hoặc audio) HOẶC timeout sau 10 giây
- ✅ Device quay về IDLE state sau response hoặc timeout

**Possible issues:**
- ❌ Server không response → Check server logs, có thể session bị stuck
- ❌ Timeout xảy ra → Server có vấn đề, cần reconnect hoặc restart server

---

### **Test Case 2: Wake Up Button → Text Input (Audio Capability Mode)**

**Objective:** Verify wake up button hoạt động và text input sau wake up nhận được audio response.

**Steps:**
1. Device ở IDLE state
2. Click "Wake Up" button
3. Wait for TTS stop (nếu có response)
4. Type text: "bay gio la may gio"
5. Click "Send"
6. Observe logs

**Expected logs:**
```
// Step 1: Click "Wake Up"
I (xxx) Application: ========== MANUAL WAKE WORD TRIGGERED ==========
I (xxx) Application: [MANUAL WAKE] Current device state: 0 (idle)
I (xxx) Application: [MANUAL WAKE] Calling OnWakeWordDetected()...
I (xxx) Protocol: [WS SEND] Wake word detect: {"session_id":"xxx","type":"listen","state":"detect","text":"Hi, Lily"}
I (xxx) Protocol: [WS SEND] Start listening: {"session_id":"xxx","type":"listen","state":"start","mode":"auto"}
I (xxx) Application: STATE: listening
I (xxx) Application: [STATE] Starting audio processing (voice input mode)

// Server response (if configured):
I (xxx) Application: [JSON] TTS message, state: start
I (xxx) Application: STATE: speaking
I (xxx) Application: << Xin chào! Tôi là Lily...
I (xxx) Application: [JSON] TTS STOP received
I (xxx) Application: [TTS] Normal voice interaction, continuing to listen
I (xxx) Application: STATE: listening
I (xxx) Application: [STATE] Starting audio processing (voice input mode)

// Step 2: Send text input
I (xxx) Application: ========== TEXT INPUT RECEIVED ==========
I (xxx) Application: [TEXT INPUT] Text: bay gio la may gio
I (xxx) Protocol: [PROTOCOL] Checking if device is listening for voice...
I (xxx) Protocol: [PROTOCOL] Device is listening for voice, need to STOP first
I (xxx) Protocol: [WS SEND] Stop listening: {"session_id":"xxx","type":"listen","state":"stop"}
I (xxx) Protocol: [PROTOCOL] Waiting 100ms for server to process STOP...
I (xxx) Protocol: [PROTOCOL] Sending TEXT INPUT message (Text Mode Flow)
I (xxx) Protocol: [PROTOCOL] Text message: {"session_id":"xxx","type":"listen","state":"detect","text":"bay gio la may gio"}
I (xxx) Protocol: [WS SEND] Text input: {"session_id":"xxx","type":"listen","state":"detect","text":"bay gio la may gio"}

// Server response:
I (xxx) Application: [JSON] Received JSON message, type: stt
I (xxx) Application: >> bay gio la may gio  ← Server echo
I (xxx) Application: [JSON] TTS message, state: start
I (xxx) Application: STATE: speaking
I (xxx) Application: << Bây giờ là 10 giờ 30 phút
I (xxx) Application: [JSON] TTS STOP received
I (xxx) Application: [TTS] Text input response finished, returning to idle
I (xxx) Application: STATE: idle
```

**Expected behavior:**
- ✅ Wake Up button triggers wake word flow
- ✅ Device gửi wake word detect + start listening
- ✅ Device enables audio processing (gửi audio frames)
- ✅ Server response với TTS (nếu configured)
- ✅ Device quay về LISTENING state sau TTS stop
- ✅ Text input gửi "listen stop" TRƯỚC STT message
- ✅ Server nhận STT và trả lời ĐÚNG nội dung
- ✅ Device phát TTS audio (nếu server gửi binary frames)

---

### **Test Case 3: Wake Up From LISTENING State**

**Objective:** Verify wake up button hoạt động khi device đang ở LISTENING state (sau text input).

**Steps:**
1. Send text input (Test Case 1)
2. Wait for response hoặc timeout
3. Device should be in IDLE state
4. Click "Wake Up" button
5. Observe logs

**Expected logs:**
```
// After Test Case 1, device is in IDLE state
I (xxx) Application: STATE: idle

// Click "Wake Up"
I (xxx) Application: ========== MANUAL WAKE WORD TRIGGERED ==========
I (xxx) Application: [MANUAL WAKE] Current device state: 0 (idle)
I (xxx) Application: [MANUAL WAKE] Calling OnWakeWordDetected()...
I (xxx) Protocol: [WS SEND] Wake word detect: {...}
I (xxx) Protocol: [WS SEND] Start listening: {...}
I (xxx) Application: STATE: listening
```

**Expected behavior:**
- ✅ Wake Up button hoạt động bình thường
- ✅ Device gửi wake word detect + start listening
- ✅ Device chuyển sang LISTENING state

---

### **Test Case 4: Multiple Text Inputs**

**Objective:** Verify multiple text inputs hoạt động liên tiếp.

**Steps:**
1. Send text input: "hom nay la thu may"
2. Wait for response
3. Send text input: "bay gio la may gio"
4. Wait for response
5. Send text input: "thoi tiet hom nay the nao"
6. Observe logs

**Expected behavior:**
- ✅ Mỗi text input đều được gửi thành công
- ✅ Device reset về IDLE sau mỗi response
- ✅ Không có timeout errors
- ✅ Server trả lời đúng nội dung cho mỗi câu hỏi

---

## 🐛 DEBUGGING GUIDE

### **Issue: Server không response cho text input**

**Symptoms:**
- Logs có STT message được gửi
- Không có TTS start/stop
- Timeout sau 10 giây

**Possible causes:**
1. **Server session bị stuck** → Reconnect WebSocket
2. **Server không nhận được STT message** → Check server logs
3. **Server đang chờ audio frames** → Check session audio capability flag

**Solutions:**
- Restart device (reconnect WebSocket)
- Check server logs: `journalctl -u xiaozhi-server -f`
- Verify server WebSocket endpoint is working

---

### **Issue: Wake Up button không hoạt động**

**Symptoms:**
- Click "Wake Up" → Không có logs
- Device không chuyển state

**Possible causes:**
1. **HTTP server không chạy** → Check WiFi connection
2. **JavaScript error** → Check browser console
3. **Device state không đúng** → Check logs

**Solutions:**
- Refresh browser page
- Check browser console for errors
- Check device logs for HTTP requests

---

### **Issue: Device stuck ở LISTENING state**

**Symptoms:**
- Device ở LISTENING state lâu hơn 10 giây
- Không thể gửi text input mới

**Possible causes:**
1. **Timeout không hoạt động** → Check firmware version
2. **Clock tick không chạy** → Check FreeRTOS task

**Solutions:**
- Wait for timeout (10 seconds)
- Click "Wake Up" button để reset
- Restart device

---

## ✅ SUCCESS CRITERIA

Firmware được coi là hoạt động đúng nếu:

1. ✅ **Text input without wake up** → Server response (text hoặc audio)
2. ✅ **Wake up button** → Device gửi wake word detect + start listening
3. ✅ **Text input after wake up** → Server response với audio (nếu có audio capability)
4. ✅ **Timeout** → Device tự động reset về IDLE sau 10 giây nếu không có response
5. ✅ **Multiple text inputs** → Mỗi input đều hoạt động độc lập
6. ✅ **Wake up from any state** → Button hoạt động từ mọi state

---

**Hãy flash firmware và test theo plan này!** 🚀

Paste logs đầy đủ cho từng test case để tôi verify! 💪

