# 📘 SERVER PROTOCOL RULES - Tài Liệu Qui Tắc Giao Tiếp WebSocket

**Version:** 1.0  
**Date:** 2025-11-11  
**Firmware:** xiaozhi-esp32-2.0.4  
**Server:** Xiaozhi WebSocket Server (ws://IP:8000/xiaozhi/v1/)

---

## 📋 MỤC LỤC

1. [Session Management](#1-session-management)
2. [Message Flow Rules](#2-message-flow-rules)
3. [Critical Rules - MUST READ](#3-critical-rules---must-read)
4. [Device State Transitions](#4-device-state-transitions)
5. [Root Cause Analysis](#5-root-cause-analysis---vấn-đề-hiện-tại)
6. [Troubleshooting Guide](#6-troubleshooting-guide)
7. [Best Practices](#7-best-practices)

---

## 1. SESSION MANAGEMENT

### 1.1 Session Lifecycle

```
Client → Server: {"type":"hello","device_id":"xxx","version":"1.0.0"}
Server → Client: {"type":"welcome","session_id":"abc123..."}

[Session is now active, session_id must be included in all subsequent messages]

Client ↔ Server: Interactions (wake word, STT, TTS, audio frames)

[Session ends when WebSocket connection closes]
```

### 1.2 Session ID Persistence

- **Session ID** được server gửi trong `welcome` message
- Client **PHẢI** lưu `session_id` và gửi kèm trong **MỌI** message tiếp theo
- Format: `{"session_id":"abc123...","type":"xxx",...}`

### 1.3 Session Reset Rules

**Session BỊ RESET khi:**
- ❌ WebSocket connection bị đóng (disconnect)
- ❌ Client gửi `hello` message mới (reconnect)
- ❌ Server timeout (không có activity trong X phút)

**Session KHÔNG BỊ RESET khi:**
- ✅ TTS stop (session vẫn active)
- ✅ Listen stop (session vẫn active)
- ✅ Abort message (session vẫn active)

### 1.4 Audio Capability Flag

**Server tracks `has_audio_capability` flag PER SESSION:**

```python
class Session:
    def __init__(self):
        self.has_audio_capability = False  # Default: text-only mode
        
    def on_audio_frame_received(self, frame):
        # ANY audio frame received → Set capability flag
        self.has_audio_capability = True
        
    def on_text_message(self, text):
        if self.has_audio_capability:
            # Client can receive audio
            response = generate_tts_audio(text)  # ✅ AUDIO!
        else:
            # Client is text-only
            response = generate_text_only(text)  # ❌ TEXT ONLY!
```

**Khi nào flag được set?**
- ✅ Server nhận **BẤT KỲ** binary audio frame nào từ client
- ✅ Flag được set **NGAY LẬP TỨC** và **PERSISTENT** trong session

**Khi nào flag bị clear?**
- ❌ **KHÔNG BAO GIỜ** bị clear trong suốt session lifecycle
- ❌ Chỉ bị clear khi session reset (reconnect)

**Ý nghĩa:**
- Nếu client đã gửi audio frames (wake word, voice input), server sẽ **LUÔN** gửi TTS audio cho mọi request tiếp theo trong session đó
- Nếu client chưa bao giờ gửi audio frames, server chỉ gửi TTS text

---

## 2. MESSAGE FLOW RULES

### 2.1 Voice Interaction Flow (Standard)

```
┌─────────────────────────────────────────────────────────────────┐
│ VOICE INTERACTION FLOW                                          │
├─────────────────────────────────────────────────────────────────┤
│                                                                 │
│ 1. Client: Wake word detected                                  │
│    → {"type":"listen","state":"detect"}                        │
│                                                                 │
│ 2. Client: Start listening                                     │
│    → {"type":"listen","state":"start","mode":"realtime"}       │
│                                                                 │
│ 3. Client: Send audio frames (binary WebSocket frames)         │
│    → Binary frames (Opus/PCM audio data)                       │
│    → Server sets session.has_audio_capability = TRUE           │
│                                                                 │
│ 4. Client: Stop listening                                      │
│    → {"type":"listen","state":"stop"}                          │
│                                                                 │
│ 5. Server: VAD processing → ASR → STT result                   │
│    → {"type":"stt","text":"user speech"}                       │
│                                                                 │
│ 6. Server: LLM processing → TTS start                          │
│    → {"type":"tts","state":"start"}                            │
│                                                                 │
│ 7. Server: Send TTS audio frames (binary)                      │
│    → Binary frames (Opus/PCM audio data)                       │
│                                                                 │
│ 8. Server: TTS stop                                            │
│    → {"type":"tts","state":"stop"}                             │
│                                                                 │
│ 9. Device: Return to LISTENING state (continue conversation)   │
│    → Device sends "start listening" again                      │
│    → Ready for next voice input                                │
│                                                                 │
└─────────────────────────────────────────────────────────────────┘
```

**Device State Transitions:**
```
IDLE → (wake word) → LISTENING → (TTS start) → SPEAKING → (TTS stop) → LISTENING
```

**Key Points:**
- ✅ Sau TTS stop, device **TỰ ĐỘNG** quay về LISTENING state
- ✅ Device **TỰ ĐỘNG** gửi "start listening" lại
- ✅ Device **TỰ ĐỘNG** bật audio processing (gửi audio frames)
- ✅ Conversation tiếp tục cho đến khi user timeout hoặc manual stop

---

### 2.2 Text Input Flow (Sau Wake Up)

```
┌─────────────────────────────────────────────────────────────────┐
│ TEXT INPUT FLOW (AFTER WAKE UP)                                │
├─────────────────────────────────────────────────────────────────┤
│                                                                 │
│ PREREQUISITE: User đã click "Wake Up" button trước đó          │
│               → Session đã có has_audio_capability = TRUE       │
│                                                                 │
│ 1. Client: Send STT message only                               │
│    → {"type":"stt","text":"user text input"}                   │
│                                                                 │
│ 2. Server: LLM processing → TTS start                          │
│    → {"type":"tts","state":"start"}                            │
│                                                                 │
│ 3. Server: Send TTS audio frames (binary)                      │
│    → Binary frames (because has_audio_capability = TRUE)       │
│                                                                 │
│ 4. Server: TTS stop                                            │
│    → {"type":"tts","state":"stop"}                             │
│                                                                 │
│ 5. Device: Should return to IDLE (NOT LISTENING)               │
│    → is_text_input_mode_ = TRUE → Go to IDLE                   │
│    → Stop audio processing                                     │
│                                                                 │
│ ⚠️  PROBLEM: Device currently returns to LISTENING!            │
│     → Device sends "start listening" again                     │
│     → Device starts audio processing                           │
│     → Server expects audio frames                              │
│     → Next text input will be IGNORED!                         │
│                                                                 │
└─────────────────────────────────────────────────────────────────┘
```

**Expected Device State Transitions:**
```
IDLE → (text input) → LISTENING → (TTS start) → SPEAKING → (TTS stop) → IDLE ✅
```

**Actual Device State Transitions (BUG):**
```
IDLE → (wake up) → LISTENING → (TTS stop) → LISTENING → (text input) → ??? ❌
```

---

### 2.3 Text Input Flow (Không Wake Up)

```
┌─────────────────────────────────────────────────────────────────┐
│ TEXT INPUT FLOW (NO WAKE UP)                                   │
├─────────────────────────────────────────────────────────────────┤
│                                                                 │
│ PREREQUISITE: User CHƯA click "Wake Up"                        │
│               → Session has_audio_capability = FALSE            │
│                                                                 │
│ 1. Client: Send STT message only                               │
│    → {"type":"stt","text":"user text input"}                   │
│                                                                 │
│ 2. Server: LLM processing → TTS start                          │
│    → {"type":"tts","state":"start"}                            │
│                                                                 │
│ 3. Server: Send TTS TEXT only (NO audio frames)                │
│    → {"type":"tts","state":"sentence_start","text":"..."}      │
│    → NO binary frames!                                         │
│                                                                 │
│ 4. Server: TTS stop                                            │
│    → {"type":"tts","state":"stop"}                             │
│                                                                 │
│ 5. Device: Return to IDLE                                      │
│    → is_text_input_mode_ = TRUE → Go to IDLE                   │
│                                                                 │
└─────────────────────────────────────────────────────────────────┘
```

**Device State Transitions:**
```
IDLE → (text input) → LISTENING → (TTS start) → SPEAKING → (TTS stop) → IDLE ✅
```

---

## 3. CRITICAL RULES - MUST READ

### ⚠️ Rule 1: Wake Message KHÔNG Được Có Field "text"

**WRONG:**
```json
{"type":"listen","state":"detect","text":"text_input"}
```

**Hậu quả:**
- Server lưu `"text_input"` làm user input
- Server **IGNORE** STT message sau đó
- Server trả lời về "text_input" thay vì user input thực sự

**CORRECT:**
```json
{"type":"listen","state":"detect"}
```

---

### ⚠️ Rule 2: Dummy Audio Frames GÂY LỖI NGHIÊM TRỌNG

**WRONG:**
```cpp
// Send 3 dummy audio frames (silent audio)
for (int i = 0; i < 3; i++) {
    std::vector<uint8_t> dummy_audio(160, 0);
    protocol_->SendAudio(dummy_audio);
}
```

**Hậu quả:**
- Server runs ASR on dummy frames
- ASR detects noise as "Lily" hoặc random text
- Server lưu ASR result làm user input
- Server **IGNORE** STT message sau đó
- Server trả lời sai nội dung

**CORRECT:**
- Chỉ gửi **REAL** audio frames từ microphone
- Hoặc KHÔNG gửi audio frames nếu là text input

---

### ⚠️ Rule 3: STT Message Chỉ Được Gửi Khi Nào?

**Option A: Sau Wake Word Flow (Voice Interaction)**
```
wake detect → start listening → audio frames → stop listening
→ Server gửi STT result
→ Client KHÔNG cần gửi STT message
```

**Option B: Text Input (Manual STT)**
```
Client gửi STT message trực tiếp
→ {"type":"stt","text":"user text"}
→ Server xử lý như user input
```

**IMPORTANT:**
- Nếu server đã nhận audio frames và đang chờ "stop listening", việc gửi STT message có thể gây conflict
- Best practice: Chỉ gửi STT message khi KHÔNG có audio frames trước đó

---

### ⚠️ Rule 4: Device State Sau TTS Stop

**Code logic hiện tại:**
```cpp
if (was_text_input) {
    // Text input → Go to IDLE
    SetDeviceState(kDeviceStateIdle);
} else {
    // Voice input → Continue LISTENING
    SetDeviceState(kDeviceStateListening);
}
```

**Vấn đề:**
- Flag `is_text_input_mode_` được set khi gửi text input
- Nhưng nếu user click "Wake Up" trước đó, device đã ở LISTENING state
- Sau wake up TTS stop → Device quay về LISTENING
- Khi gửi text input → Device vẫn ở LISTENING
- Sau text input TTS stop → Device quay về IDLE (CORRECT!)

**Nhưng:**
- Giữa wake up TTS stop và text input, device đang ở LISTENING state
- Device đang gửi audio frames liên tục
- Server đang chạy ASR trên audio frames
- Khi user gửi text input, server có thể đã có STT result từ audio!

---

### ⚠️ Rule 5: Session Audio Capability Flag

**CRITICAL:**
- Flag `has_audio_capability` **KHÔNG BAO GIỜ** bị clear trong session
- Một khi đã gửi audio frames, mọi response sau đó đều là audio
- Không thể "downgrade" từ audio mode về text mode trong cùng session
- Muốn text-only mode → Phải reconnect (new session)

---

## 4. DEVICE STATE TRANSITIONS

### 4.1 State Diagram

```
┌──────────────────────────────────────────────────────────────┐
│                    DEVICE STATE MACHINE                      │
├──────────────────────────────────────────────────────────────┤
│                                                              │
│  ┌─────────┐                                                │
│  │  IDLE   │ ← Default state, wake word detection enabled  │
│  └────┬────┘                                                │
│       │                                                     │
│       ├─ (wake word detected) ──→ LISTENING                │
│       ├─ (text input sent) ──────→ LISTENING                │
│       └─ (manual wake up) ────────→ LISTENING                │
│                                                              │
│  ┌────────────┐                                             │
│  │ LISTENING  │ ← Waiting for voice/text input             │
│  └─────┬──────┘                                             │
│        │                                                    │
│        ├─ (TTS start received) ──→ SPEAKING                │
│        └─ (timeout / manual stop) ──→ IDLE                 │
│                                                              │
│  ┌────────────┐                                             │
│  │  SPEAKING  │ ← Playing TTS audio response               │
│  └─────┬──────┘                                             │
│        │                                                    │
│        ├─ (TTS stop + voice mode) ──→ LISTENING ✅         │
│        ├─ (TTS stop + text mode) ───→ IDLE ✅              │
│        └─ (abort / wake word) ───────→ LISTENING            │
│                                                              │
└──────────────────────────────────────────────────────────────┘
```

### 4.2 State Transition Rules

| From State | Event | To State | Audio Processing | Wake Word Detection |
|------------|-------|----------|------------------|---------------------|
| IDLE | Wake word detected | LISTENING | ✅ Enabled | ❌ Disabled |
| IDLE | Text input sent | LISTENING | ❌ Disabled | ❌ Disabled |
| IDLE | Manual wake up | LISTENING | ✅ Enabled | ❌ Disabled |
| LISTENING | TTS start | SPEAKING | ⏸️ Paused | ❌ Disabled |
| SPEAKING | TTS stop (voice) | LISTENING | ✅ Enabled | ❌ Disabled |
| SPEAKING | TTS stop (text) | IDLE | ❌ Disabled | ✅ Enabled |
| SPEAKING | Abort | LISTENING | ✅ Enabled | ❌ Disabled |

### 4.3 Text Input Mode vs Voice Input Mode

**Voice Input Mode:**
- `is_text_input_mode_ = FALSE`
- Audio processing **ENABLED**
- Device gửi audio frames liên tục
- Sau TTS stop → Quay về **LISTENING**

**Text Input Mode:**
- `is_text_input_mode_ = TRUE`
- Audio processing **DISABLED**
- Device KHÔNG gửi audio frames
- Sau TTS stop → Quay về **IDLE**

---

## 5. ROOT CAUSE ANALYSIS - Vấn Đề Hiện Tại

### 5.1 Vấn Đề: Server Không Trả Lời Text Input Sau Wake Up

**Scenario:**
1. User clicks "Wake Up" button
2. Device gửi wake word detect + start listening + audio frames
3. Server responds (giới thiệu bản thân)
4. Device receives TTS stop → Quay về LISTENING state
5. Device **TỰ ĐỘNG** gửi "start listening" lại
6. Device **TỰ ĐỘNG** bật audio processing (gửi audio frames)
7. User types text: "hom nay la ngay bao nhieu"
8. Device gửi STT message
9. **Server KHÔNG trả lời!** ❌

### 5.2 Root Cause

**Phân tích từ logs:**

```
I (34602) Application: [TTS] Normal voice interaction, continuing to listen
I (34652) Application: [STATE] Starting audio processing (voice input mode)
```

**Vấn đề:**
- Sau wake up TTS stop, device quay về LISTENING state
- Device tự động gửi "start listening" message
- Device tự động bật audio processing
- **Server đang chờ audio frames!**

**Khi user gửi text input:**
- Device gửi STT message: `{"type":"stt","text":"hom nay la ngay bao nhieu"}`
- Nhưng server đang ở trạng thái "listening for audio"
- Server có thể:
  - **Option A:** Ignore STT message (đang chờ audio frames)
  - **Option B:** Accept STT nhưng conflict với audio stream
  - **Option C:** Process STT nhưng ASR từ audio frames override nó

**Kết luận:**
- Server protocol **KHÔNG HỖ TRỢ** gửi STT message trong khi đang listening for audio
- Phải **STOP LISTENING** trước khi gửi STT message

---

## 6. TROUBLESHOOTING GUIDE

### 6.1 Vấn Đề: Server Không Trả Lời Text Input

**Triệu chứng:**
- Device gửi STT message
- Server không gửi TTS response
- Device stuck ở LISTENING state

**Nguyên nhân:**
- Server đang ở "listening for audio" state
- Server ignore STT message

**Giải pháp:**
- Gửi "listen stop" trước khi gửi STT message
- Hoặc không click "Wake Up" trước khi gửi text

### 6.2 Vấn Đề: Server Trả Lời Sai Nội Dung

**Triệu chứng:**
- User gửi text: "bay gio la may gio"
- Server trả lời về "Lily" hoặc nội dung khác

**Nguyên nhân:**
- Wake message có field "text"
- Hoặc dummy audio frames bị ASR detect nhầm

**Giải pháp:**
- Xóa field "text" khỏi wake message
- Không gửi dummy audio frames

### 6.3 Vấn Đề: Server Chỉ Gửi Text, Không Gửi Audio

**Triệu chứng:**
- Server gửi TTS text
- Không có binary audio frames
- Device không phát âm thanh

**Nguyên nhân:**
- Session chưa có `has_audio_capability = TRUE`
- Client chưa gửi audio frames

**Giải pháp:**
- Click "Wake Up" trước khi gửi text input
- Hoặc chấp nhận text-only response

---

## 7. BEST PRACTICES

### 7.1 Workflow Đề Xuất: Text Input Qua Web Interface

**Option A: Text-Only Mode (Đơn Giản Nhất)**
```
1. User types text
2. User clicks "Send"
3. Device gửi STT message
4. Server responds với TEXT only
5. Device hiển thị text (không phát âm thanh)
6. Device quay về IDLE
```

**Pros:** Đơn giản, không cần wake up  
**Cons:** Không có audio response

---

**Option B: Wake Up + Stop + Text (Phức Tạp Nhưng Hoạt Động)**
```
1. User clicks "Wake Up"
2. Device gửi wake detect + start listening + audio frames
3. Server sets has_audio_capability = TRUE
4. Device GỬI "LISTEN STOP" ngay lập tức
5. User types text
6. User clicks "Send"
7. Device gửi STT message
8. Server responds với AUDIO
9. Device phát âm thanh
10. Device quay về IDLE
```

**Pros:** Có audio response  
**Cons:** Phức tạp, cần thêm "listen stop" message

---

**Option C: Separate Wake Up Session (Đề Xuất)**
```
Mỗi lần gửi text input:
1. Device mở audio channel (nếu chưa mở)
2. Device gửi wake detect
3. Device gửi start listening
4. Device gửi 1-2 audio frames (để set audio capability)
5. Device gửi listen stop
6. Device gửi STT message
7. Server responds với AUDIO
8. Device phát âm thanh
9. Device quay về IDLE
```

**Pros:** Tự động, user không cần click "Wake Up"  
**Cons:** Gửi nhiều messages, có thể chậm

---

### 7.2 Workflow Đề Xuất: Voice Interaction

```
1. User nói "Hi, Lily"
2. Device detects wake word
3. Device gửi wake detect + start listening
4. Device gửi audio frames
5. User nói câu hỏi
6. Device gửi listen stop (hoặc auto stop)
7. Server gửi STT result
8. Server gửi TTS audio
9. Device phát âm thanh
10. Device quay về LISTENING (tiếp tục conversation)
```

---

## 8. GIẢI PHÁP CODE - FIX TEXT INPUT AFTER WAKE UP

### 8.1 Vấn Đề Cần Fix

**Current Behavior:**
```
Wake Up → LISTENING (audio processing ON)
→ TTS stop → LISTENING (audio processing ON again!)
→ Text input → STT message sent
→ Server IGNORES (đang chờ audio frames)
```

**Expected Behavior:**
```
Wake Up → LISTENING (audio processing ON)
→ TTS stop → LISTENING (audio processing ON)
→ Text input → STOP LISTENING first
→ STT message sent
→ Server responds ✅
```

---

### 8.2 Giải Pháp A: Gửi "Listen Stop" Trước STT

**File:** `main/protocols/protocol.cc`

**Sửa `SendTextMessage()`:**

```cpp
void Protocol::SendTextMessage(const std::string& text_message) {
    ESP_LOGI(TAG, "[PROTOCOL] ========== SendTextMessage() START ==========");
    ESP_LOGI(TAG, "[PROTOCOL] Original text: %s", text_message.c_str());

    // Escape special characters in JSON
    std::string escaped_text;
    escaped_text.reserve(text_message.size());
    for (char c : text_message) {
        switch (c) {
            case '"':  escaped_text += "\\\""; break;
            case '\\': escaped_text += "\\\\"; break;
            case '\n': escaped_text += "\\n"; break;
            case '\r': escaped_text += "\\r"; break;
            case '\t': escaped_text += "\\t"; break;
            default:   escaped_text += c; break;
        }
    }

    ESP_LOGI(TAG, "[PROTOCOL] Escaped text: %s", escaped_text.c_str());
    ESP_LOGI(TAG, "[PROTOCOL] Session ID: %s", session_id_.c_str());

    // STRATEGY: Stop Listening + STT Mode
    // If device is currently listening (after wake up), we need to stop listening first
    // before sending STT message, otherwise server will ignore it

    ESP_LOGI(TAG, "[PROTOCOL] Checking if device is listening...");
    auto& app = Application::GetInstance();
    if (app.GetDeviceState() == kDeviceStateListening && !app.IsTextInputMode()) {
        // Device is in voice listening mode, need to stop first
        ESP_LOGI(TAG, "[PROTOCOL] Device is listening for voice, sending STOP first");

        std::string stop_msg = "{\"session_id\":\"" + session_id_ +
                              "\",\"type\":\"listen\",\"state\":\"stop\"}";
        SendText(stop_msg);
        ESP_LOGI(TAG, "[PROTOCOL] STOP listening message sent");

        // Wait a bit for server to process stop
        vTaskDelay(pdMS_TO_TICKS(100));
    }

    // Send STT message with user text
    std::string stt_msg = "{\"session_id\":\"" + session_id_ +
                         "\",\"type\":\"stt\",\"text\":\"" + escaped_text + "\"}";

    ESP_LOGI(TAG, "[PROTOCOL] Sending STT message");
    ESP_LOGI(TAG, "[PROTOCOL] STT message: %s", stt_msg.c_str());
    SendText(stt_msg);
    ESP_LOGI(TAG, "[PROTOCOL] STT message sent");

    ESP_LOGI(TAG, "[PROTOCOL] ========== SendTextMessage() COMPLETE ==========");
}
```

**Thêm method helper vào `main/application.h`:**

```cpp
bool IsTextInputMode() const { return is_text_input_mode_; }
```

---

### 8.3 Giải Pháp B: Disable Audio Processing Khi Text Input

**File:** `main/application.cc`

**Sửa `SendTextInput()`:**

```cpp
void Application::SendTextInput(const std::string& text) {
    ESP_LOGI(TAG, "========== TEXT INPUT START ==========");
    ESP_LOGI(TAG, "Sending text input: %s", text.c_str());

    if (text.empty()) {
        ESP_LOGW(TAG, "Empty text input, ignoring");
        return;
    }

    Schedule([this, text]() {
        ESP_LOGI(TAG, "[TEXT INPUT] Scheduled task started");

        // If device is currently listening for voice, stop audio processing first
        if (device_state_ == kDeviceStateListening && !is_text_input_mode_) {
            ESP_LOGI(TAG, "[TEXT INPUT] Device is listening for voice, stopping audio processing");
            audio_service_.EnableVoiceProcessing(false);

            // Send listen stop to server
            if (protocol_) {
                protocol_->SendStopListening();
            }

            // Wait for stop to be processed
            vTaskDelay(pdMS_TO_TICKS(100));
        }

        // Open audio channel if not already opened
        bool channel_was_opened = protocol_->IsAudioChannelOpened();
        if (!channel_was_opened) {
            ESP_LOGI(TAG, "[TEXT INPUT] Opening audio channel...");
            SetDeviceState(kDeviceStateConnecting);
            if (!protocol_->OpenAudioChannel()) {
                ESP_LOGE(TAG, "[TEXT INPUT] Failed to open audio channel");
                SetDeviceState(kDeviceStateIdle);
                return;
            }
        }

        // Display user message on screen
        auto& board = Board::GetInstance();
        auto display = board.GetDisplay();
        if (display) {
            ESP_LOGI(TAG, "[TEXT INPUT] Displaying user message on screen");
            ESP_LOGI(TAG, ">> %s", text.c_str());
            display->SetChatMessage("user", text.c_str());
        }

        // Send text message
        ESP_LOGI(TAG, "[TEXT INPUT] Calling protocol_->SendTextMessage()...");
        protocol_->SendTextMessage(text);
        ESP_LOGI(TAG, "[TEXT INPUT] SendTextMessage() returned");

        // Set flag to indicate we're waiting for text input response
        ESP_LOGI(TAG, "[TEXT INPUT] Setting is_text_input_mode_ = true");
        is_text_input_mode_ = true;

        // Set device state to listening (waiting for response)
        ESP_LOGI(TAG, "[TEXT INPUT] Setting device state to LISTENING");
        SetDeviceState(kDeviceStateListening);

        ESP_LOGI(TAG, "========== TEXT INPUT SENT ==========");
    });
}
```

**Thêm method `SendStopListening()` vào `main/protocols/protocol.h`:**

```cpp
void SendStopListening();
```

**Implement trong `main/protocols/protocol.cc`:**

```cpp
void Protocol::SendStopListening() {
    std::string message = "{\"session_id\":\"" + session_id_ +
                         "\",\"type\":\"listen\",\"state\":\"stop\"}";
    SendText(message);
    ESP_LOGI(TAG, "Sent stop listening message");
}
```

---

### 8.4 Giải Pháp C: Mini Wake-Up Per Text Input (Tự Động)

**File:** `main/protocols/protocol.cc`

**Sửa `SendTextMessage()` để tự động trigger mini wake-up:**

```cpp
void Protocol::SendTextMessage(const std::string& text_message) {
    ESP_LOGI(TAG, "[PROTOCOL] ========== SendTextMessage() START ==========");

    // Escape text
    std::string escaped_text;
    for (char c : text_message) {
        switch (c) {
            case '"':  escaped_text += "\\\""; break;
            case '\\': escaped_text += "\\\\"; break;
            case '\n': escaped_text += "\\n"; break;
            case '\r': escaped_text += "\\r"; break;
            case '\t': escaped_text += "\\t"; break;
            default:   escaped_text += c; break;
        }
    }

    // STRATEGY: Mini Wake-Up Per Text Input
    // Each text input triggers a mini wake-up session to ensure audio capability

    ESP_LOGI(TAG, "[PROTOCOL] Using MINI WAKE-UP MODE");

    // Step 1: Send wake word detect (if not already in listening state)
    auto& app = Application::GetInstance();
    if (app.GetDeviceState() != kDeviceStateListening) {
        std::string wake_msg = "{\"session_id\":\"" + session_id_ +
                              "\",\"type\":\"listen\",\"state\":\"detect\"}";
        SendText(wake_msg);
        ESP_LOGI(TAG, "[PROTOCOL] Wake detect sent");
        vTaskDelay(pdMS_TO_TICKS(50));
    }

    // Step 2: Send start listening
    std::string start_msg = "{\"session_id\":\"" + session_id_ +
                           "\",\"type\":\"listen\",\"state\":\"start\",\"mode\":\"manual\"}";
    SendText(start_msg);
    ESP_LOGI(TAG, "[PROTOCOL] Start listening sent");
    vTaskDelay(pdMS_TO_TICKS(50));

    // Step 3: Send a few audio frames to set audio capability
    // Use REAL audio frames from microphone (not dummy)
    ESP_LOGI(TAG, "[PROTOCOL] Sending 2 audio frames to set capability");
    for (int i = 0; i < 2; i++) {
        // Get real audio frame from audio service
        auto& audio_service = app.GetAudioService();
        if (auto packet = audio_service.PopVoicePacket()) {
            SendAudio(std::move(packet));
            ESP_LOGI(TAG, "[PROTOCOL] Audio frame %d sent", i + 1);
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }

    // Step 4: Send stop listening
    std::string stop_msg = "{\"session_id\":\"" + session_id_ +
                          "\",\"type\":\"listen\",\"state\":\"stop\"}";
    SendText(stop_msg);
    ESP_LOGI(TAG, "[PROTOCOL] Stop listening sent");
    vTaskDelay(pdMS_TO_TICKS(50));

    // Step 5: Send STT message
    std::string stt_msg = "{\"session_id\":\"" + session_id_ +
                         "\",\"type\":\"stt\",\"text\":\"" + escaped_text + "\"}";
    SendText(stt_msg);
    ESP_LOGI(TAG, "[PROTOCOL] STT message sent: %s", stt_msg.c_str());

    ESP_LOGI(TAG, "[PROTOCOL] ========== SendTextMessage() COMPLETE ==========");
}
```

**Pros:**
- ✅ Tự động, user không cần click "Wake Up"
- ✅ Đảm bảo audio capability được set
- ✅ Server nhận đúng STT message

**Cons:**
- ❌ Phức tạp, gửi nhiều messages
- ❌ Có thể chậm (nhiều delays)
- ❌ Cần access AudioService để lấy real audio frames

---

### 8.5 Đề Xuất: Giải Pháp A (Đơn Giản Nhất)

**Tôi đề xuất sử dụng Giải Pháp A:**

**Lý do:**
1. ✅ Đơn giản, chỉ cần thêm 1 check và gửi "stop listening"
2. ✅ Không cần thay đổi nhiều code
3. ✅ Hoạt động với workflow hiện tại (user click "Wake Up" trước)
4. ✅ Không cần access AudioService
5. ✅ Delay ngắn (100ms), không ảnh hưởng UX

**Workflow:**
```
1. User clicks "Wake Up"
   → Device enters LISTENING state (audio processing ON)

2. Server responds
   → Device plays TTS
   → Device returns to LISTENING state (audio processing ON)

3. User types text and clicks "Send"
   → Device checks: Is listening? Yes!
   → Device sends "listen stop" first
   → Wait 100ms
   → Device sends STT message
   → Server responds ✅
```

---

## 9. TESTING PLAN

### 9.1 Test Case 1: Text Input After Wake Up

**Steps:**
1. Click "Wake Up" button
2. Wait for TTS response to finish
3. Type text: "bay gio la may gio"
4. Click "Send"

**Expected Logs:**
```
[PROTOCOL] Checking if device is listening...
[PROTOCOL] Device is listening for voice, sending STOP first
[PROTOCOL] STOP listening message sent
[PROTOCOL] Sending STT message
[PROTOCOL] STT message: {"type":"stt","text":"bay gio la may gio"}

[JSON] STT message received from server (echo)
>> bay gio la may gio

[JSON] TTS START received
[WS] <<<< Received BINARY frame
[AudioCodec] Set output enable to true

<< Bây giờ là 10 giờ 30 phút  ← CORRECT ANSWER!

[JSON] TTS STOP received
[TTS] Text input response finished, returning to idle
[STATE] IDLE
```

### 9.2 Test Case 2: Text Input Without Wake Up

**Steps:**
1. Do NOT click "Wake Up"
2. Type text: "bay gio la may gio"
3. Click "Send"

**Expected Logs:**
```
[PROTOCOL] Checking if device is listening...
[PROTOCOL] Device is NOT listening, sending STT directly
[PROTOCOL] Sending STT message

[JSON] TTS START received
[JSON] TTS sentence_start (TEXT ONLY, no audio frames)
<< Bây giờ là 10 giờ 30 phút

[JSON] TTS STOP received
[STATE] IDLE
```

### 9.3 Test Case 3: Multiple Text Inputs

**Steps:**
1. Click "Wake Up"
2. Wait for response
3. Type text: "hom nay la thu may"
4. Click "Send"
5. Wait for response
6. Type text: "bay gio la may gio"
7. Click "Send"

**Expected:**
- Both text inputs should receive correct responses
- Device should return to IDLE after each response

---

## 10. SUMMARY

### 10.1 Key Takeaways

1. **Session Audio Capability:**
   - Set khi server nhận audio frames
   - KHÔNG BAO GIỜ bị clear trong session
   - Quyết định response mode (audio vs text)

2. **Device State Machine:**
   - Voice interaction: IDLE → LISTENING → SPEAKING → LISTENING (loop)
   - Text input: IDLE → LISTENING → SPEAKING → IDLE (one-shot)

3. **Critical Rules:**
   - Wake message KHÔNG có field "text"
   - KHÔNG gửi dummy audio frames
   - Phải STOP LISTENING trước khi gửi STT (nếu đang listening)

4. **Best Practice:**
   - Text input sau wake up: Gửi "stop listening" trước STT
   - Text input standalone: Gửi STT trực tiếp (chấp nhận text-only)
   - Voice interaction: Để device tự động xử lý state transitions

### 10.2 Recommended Implementation

**Implement Giải Pháp A:**
- Thêm check trong `SendTextMessage()`
- Gửi "listen stop" nếu device đang listening
- Delay 100ms để server xử lý
- Gửi STT message

**Code changes:**
1. `main/protocols/protocol.cc` - Sửa `SendTextMessage()`
2. `main/application.h` - Thêm `IsTextInputMode()` getter
3. Test thoroughly với 3 test cases

---

**END OF DOCUMENT**

**Version:** 1.0
**Last Updated:** 2025-11-11
**Author:** AI Assistant
**Status:** Ready for Implementation

