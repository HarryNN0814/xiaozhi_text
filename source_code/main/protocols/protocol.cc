#include "protocol.h"
#include "../application.h"

#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#define TAG "Protocol"

void Protocol::OnIncomingJson(std::function<void(const cJSON* root)> callback) {
    on_incoming_json_ = callback;
}

void Protocol::OnIncomingAudio(std::function<void(std::unique_ptr<AudioStreamPacket> packet)> callback) {
    on_incoming_audio_ = callback;
}

void Protocol::OnAudioChannelOpened(std::function<void()> callback) {
    on_audio_channel_opened_ = callback;
}

void Protocol::OnAudioChannelClosed(std::function<void()> callback) {
    on_audio_channel_closed_ = callback;
}

void Protocol::OnNetworkError(std::function<void(const std::string& message)> callback) {
    on_network_error_ = callback;
}

void Protocol::OnConnected(std::function<void()> callback) {
    on_connected_ = callback;
}

void Protocol::OnDisconnected(std::function<void()> callback) {
    on_disconnected_ = callback;
}

void Protocol::SetError(const std::string& message) {
    error_occurred_ = true;
    if (on_network_error_ != nullptr) {
        on_network_error_(message);
    }
}

void Protocol::SendAbortSpeaking(AbortReason reason) {
    std::string message = "{\"session_id\":\"" + session_id_ + "\",\"type\":\"abort\"";
    if (reason == kAbortReasonWakeWordDetected) {
        message += ",\"reason\":\"wake_word_detected\"";
    }
    message += "}";
    SendText(message);
}

void Protocol::SendWakeWordDetected(const std::string& wake_word) {
    std::string json = "{\"session_id\":\"" + session_id_ +
                      "\",\"type\":\"listen\",\"state\":\"detect\",\"text\":\"" + wake_word + "\"}";
    ESP_LOGI(TAG, "[WS SEND] Wake word detect: %s", json.c_str());
    SendText(json);
}

void Protocol::SendStartListening(ListeningMode mode) {
    std::string message = "{\"session_id\":\"" + session_id_ + "\"";
    message += ",\"type\":\"listen\",\"state\":\"start\"";
    if (mode == kListeningModeRealtime) {
        message += ",\"mode\":\"realtime\"";
    } else if (mode == kListeningModeAutoStop) {
        message += ",\"mode\":\"auto\"";
    } else {
        message += ",\"mode\":\"manual\"";
    }
    message += "}";
    ESP_LOGI(TAG, "[WS SEND] Start listening: %s", message.c_str());
    SendText(message);
}

void Protocol::SendStopListening() {
    std::string message = "{\"session_id\":\"" + session_id_ + "\",\"type\":\"listen\",\"state\":\"stop\"}";
    ESP_LOGI(TAG, "[WS SEND] Stop listening: %s", message.c_str());
    SendText(message);
}

void Protocol::SendMcpMessage(const std::string& payload) {
    std::string message = "{\"session_id\":\"" + session_id_ + "\",\"type\":\"mcp\",\"payload\":" + payload + "}";
    SendText(message);
}

void Protocol::SendTextMessage(const std::string& text_message) {
    ESP_LOGI(TAG, "[PROTOCOL] ========== SendTextMessage() START ==========");
    ESP_LOGI(TAG, "[PROTOCOL] Original text: %s", text_message.c_str());
    ESP_LOGI(TAG, "[PROTOCOL] Text length: %d chars", text_message.length());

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
    //
    // ROOT CAUSE ANALYSIS (2025-11-11):
    //
    // ❌ PROBLEM DISCOVERED:
    //    After "Wake Up" button is clicked:
    //    1. Device sends wake detect + start listening + audio frames
    //    2. Server responds with TTS
    //    3. Device receives TTS stop → Returns to LISTENING state
    //    4. Device AUTOMATICALLY sends "start listening" again
    //    5. Device AUTOMATICALLY enables audio processing (sends audio frames)
    //    6. Server is now in "listening for audio" state
    //    7. When user sends text input → Device sends STT message
    //    8. Server IGNORES STT message (waiting for audio frames!)
    //
    // ✅ SOLUTION:
    //    Before sending STT message, check if device is currently listening for voice.
    //    If yes, send "listen stop" first to tell server we're done with audio.
    //    Then send STT message.
    //
    //    This ensures server is ready to accept STT message instead of waiting for audio.

    ESP_LOGI(TAG, "[PROTOCOL] Checking if device is listening for voice...");

    // Get device state from Application
    auto& app = Application::GetInstance();

    // STRATEGY CHANGE: Use Text Mode Flow from server documentation
    // Instead of: stop listening → STT message
    // Use: listen message with text (Text Mode Flow)
    //
    // Server Text Mode Flow:
    // Client sends: {"type":"listen","state":"detect","text":"user input"}
    // Server: Skip VAD/ASR → LLM Processing → TTS Response
    //
    // This is the CORRECT way according to server documentation!

    if (app.GetDeviceState() == kDeviceStateListening && !app.IsTextInputMode()) {
        ESP_LOGI(TAG, "[PROTOCOL] Device is listening for voice, need to STOP first");
        ESP_LOGI(TAG, "[PROTOCOL] Sending LISTEN STOP message to server...");

        // Send stop listening message using the proper method
        SendStopListening();
        ESP_LOGI(TAG, "[PROTOCOL] STOP listening message sent");

        // Wait a bit for server to process the stop message
        // This ensures server exits "listening for audio" state
        ESP_LOGI(TAG, "[PROTOCOL] Waiting 100ms for server to process STOP...");
        vTaskDelay(pdMS_TO_TICKS(100));
        ESP_LOGI(TAG, "[PROTOCOL] Wait complete, server should be ready for text input");
    } else {
        ESP_LOGI(TAG, "[PROTOCOL] Device is NOT listening for voice, can send text directly");
    }

    // Send text input using Text Mode Flow (listen message with text)
    // This is the CORRECT protocol according to server documentation
    std::string text_msg = "{\"session_id\":\"" + session_id_ +
                          "\",\"type\":\"listen\",\"state\":\"detect\",\"text\":\"" + escaped_text + "\"}";

    ESP_LOGI(TAG, "[PROTOCOL] Sending TEXT INPUT message (Text Mode Flow)");
    ESP_LOGI(TAG, "[PROTOCOL] Text message: %s", text_msg.c_str());
    ESP_LOGI(TAG, "[WS SEND] Text input: %s", text_msg.c_str());
    SendText(text_msg);
    ESP_LOGI(TAG, "[PROTOCOL] Text message sent");

    ESP_LOGI(TAG, "[PROTOCOL] ========== SendTextMessage() COMPLETE ==========");
    ESP_LOGI(TAG, "[PROTOCOL] Server should now process STT and respond");
    ESP_LOGI(TAG, "[PROTOCOL] Expected: TTS start → Audio frames (if audio capability set) → TTS stop");
}

bool Protocol::IsTimeout() const {
    const int kTimeoutSeconds = 120;
    auto now = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::seconds>(now - last_incoming_time_);
    bool timeout = duration.count() > kTimeoutSeconds;
    if (timeout) {
        ESP_LOGE(TAG, "Channel timeout %ld seconds", (long)duration.count());
    }
    return timeout;
}
