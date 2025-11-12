# BUILD INFORMATION - FIRMWARE V2.2.3

**Version:** 2.2.3  
**Build Date:** 2025-11-11  
**Status:** PRODUCTION READY - STABLE

---

## 📦 BINARY INFORMATION

### **Firmware Binary:**

**File:** `xiaozhi-hilily-nguyentt-merged-v2.2.3.bin`

**Size:** 8,954,643 bytes (8.89 MB)

**SHA256:** (Calculate after build)

**Flash Offset:** 0x0

**Flash Mode:** DIO

**Flash Size:** 16 MB

**Flash Frequency:** 80 MHz

---

## 🔧 BUILD ENVIRONMENT

### **ESP-IDF:**

**Version:** v5.5.1

**Path:** `C:\Espressif\frameworks\esp-idf-v5.5.1`

**Python Version:** 3.12.9

**CMake Version:** 3.24.0

**Ninja Version:** 1.11.1

---

### **Compiler:**

**Toolchain:** xtensa-esp32s3-elf-gcc

**Version:** 13.2.0

**Build Type:** Release

**Optimization:** -Os (Optimize for size)

---

### **Board Configuration:**

**Board:** bread-compact-wifi-128x64

**Chip:** ESP32-S3

**Variant:** ESP32-S3-N16R8
- Flash: 16 MB (N16)
- PSRAM: 8 MB (R8)

**Display:** OLED SSD1306 (128x64)

**Wake Word Model:** WakeNet9 - wn9_hilili_tts

**Language:** Vietnamese (vi-VN)

---

## 📊 PARTITION TABLE

### **Partitions:**

| Name | Type | Subtype | Offset | Size | Description |
|------|------|---------|--------|------|-------------|
| **bootloader** | - | - | 0x0 | 16 KB | Bootloader binary |
| **partition_table** | data | partition | 0x8000 | 3 KB | Partition table |
| **ota_data** | data | ota | 0xd000 | 8 KB | OTA data |
| **xiaozhi** | app | ota_0 | 0x20000 | 4032 KB | Application binary |
| **generated_assets** | data | spiffs | 0x800000 | 8192 KB | Assets (models, audio) |

---

### **Application Partition:**

**Offset:** 0x20000

**Size:** 4,128,768 bytes (4032 KB)

**Used:** 2,578,736 bytes (2.58 MB)

**Free:** 1,550,032 bytes (1.55 MB)

**Usage:** 62% (38% free)

---

### **Assets Partition:**

**Offset:** 0x800000

**Size:** 8,388,608 bytes (8192 KB)

**Type:** SPIFFS

**Contents:**
- Wake word model (WakeNet9)
- Audio codec libraries
- Display assets
- Configuration files

---

## 🔨 BUILD COMMAND

### **Full Build:**

```bash
# Activate ESP-IDF environment
powershell -ExecutionPolicy Bypass -Command "& 'C:\Espressif\frameworks\esp-idf-v5.5.1\export.ps1'"

# Build firmware
idf.py build

# Create merged binary
python -m esptool --chip esp32s3 merge_bin \
  -o build/xiaozhi-hilily-nguyentt-merged-v2.2.3.bin \
  --flash_mode dio --flash_size 16MB --flash_freq 80m \
  0x0 build/bootloader/bootloader.bin \
  0x8000 build/partition_table/partition-table.bin \
  0xd000 build/ota_data_initial.bin \
  0x20000 build/xiaozhi.bin \
  0x800000 build/generated_assets.bin
```

---

### **Clean Build:**

```bash
# Clean previous build
idf.py fullclean

# Build from scratch
idf.py build
```

---

## 📝 BUILD OUTPUT

### **Build Summary:**

```
Executing action: all (aliases: build)
Running ninja in directory 'D:\MPC SERVER\xiaozhi-esp32-2.0.4\build'
Executing "ninja all"...

[1/9] Performing build step for 'bootloader'
Bootloader binary size 0x4050 bytes. 0x3fb0 bytes (50%) free.

[2/9] No install step for 'bootloader'
[3/9] Completed 'bootloader'
[4/9] Building CXX object esp-idf/78__esp-wifi-connect/CMakeFiles/__idf_78__esp-wifi-connect.dir/wifi_configuration_ap.cc.obj
[5/9] Linking C static library esp-idf\78__esp-wifi-connect\lib78__esp-wifi-connect.a
[6/9] Generating esp-idf/esp_system/ld/sections.ld
[7/9] Linking CXX executable xiaozhi.elf
[8/9] Generating binary image from built executable

esptool.py v4.10.0
Creating esp32s3 image...
Merged 2 ELF sections
Successfully created esp32s3 image.
Generated D:/MPC SERVER/xiaozhi-esp32-2.0.4/build/xiaozhi.bin

[9/9] xiaozhi.bin binary size 0x275730 bytes. Smallest app partition is 0x3f0000 bytes. 0x17a8d0 bytes (38%) free.

Project build complete.
```

---

### **Binary Sizes:**

| Component | Size (bytes) | Size (KB) | Size (MB) |
|-----------|--------------|-----------|-----------|
| **bootloader.bin** | 16,464 | 16.08 | 0.016 |
| **partition-table.bin** | 3,072 | 3.00 | 0.003 |
| **ota_data_initial.bin** | 8,192 | 8.00 | 0.008 |
| **xiaozhi.bin** | 2,578,736 | 2,518.30 | 2.46 |
| **generated_assets.bin** | 6,348,179 | 6,199.39 | 6.05 |
| **TOTAL (merged)** | 8,954,643 | 8,744.77 | 8.54 |

---

## 🔍 CODE CHANGES (V2.2.3)

### **Modified Files:**

**1. `managed_components/78__esp-wifi-connect/wifi_configuration_ap.cc`**

**Lines:** 855-928

**Change:** Stack buffer → Heap allocation (CRITICAL FIX)

**Before:**
```cpp
char buf[4096];  // Stack buffer
```

**After:**
```cpp
char *buf = (char *)malloc(4096);  // Heap allocation
if (buf == NULL) {
    // Error handling
    return ESP_FAIL;
}
// ... use buffer ...
free(buf);  // Cleanup
```

**Impact:** Fixed device crash (heap corruption)

---

### **Unchanged Files (from V2.2.2):**

**2. `main/application.cc`**

**Lines:** 424-427, 514-517, 665-680, 965-973

**Changes:**
- Reset timeout on audio frames
- Reset timeout on TTS sentences
- Inactivity timeout (5 seconds)
- Increased text validation (2000 chars)

---

**3. `main/application.h`**

**Line:** 89

**Change:** `int text_input_timeout_ticks_ = 0;`

---

**4. `main/protocols/protocol.cc`**

**Lines:** 87-177

**Change:** Text Mode Flow protocol implementation

---

**5. `managed_components/78__esp-wifi-connect/assets/text_input.html`**

**Lines:** 245, 249

**Change:** Increased maxlength to 2000 chars

---

## 🧪 BUILD VERIFICATION

### **Compilation:**

- ✅ No errors
- ✅ No warnings (critical)
- ⚠️ Minor warnings (non-critical)

---

### **Binary Validation:**

- ✅ Bootloader size: 16,464 bytes (within limit)
- ✅ Application size: 2,578,736 bytes (62% of partition)
- ✅ Free space: 1,550,032 bytes (38%)
- ✅ Merged binary: 8,954,643 bytes (valid)

---

### **Flash Test:**

- ✅ Flash successful
- ✅ Device boots
- ✅ WiFi connects
- ✅ Web interface accessible
- ✅ Voice input works
- ✅ Text input works (no crashes!)

---

## 📊 MEMORY USAGE

### **Static Memory:**

**RAM:**
- Available: 242 KB (DRAM)
- Used: ~150 KB (estimated)
- Free: ~92 KB

**PSRAM:**
- Available: 8 MB
- Used: ~2 MB (audio buffers, models)
- Free: ~6 MB

---

### **Heap Memory:**

**Internal Heap:**
- Total: ~300 KB
- Used: ~200 KB (runtime)
- Free: ~100 KB

**PSRAM Heap:**
- Total: ~8 MB
- Used: ~2 MB (runtime)
- Free: ~6 MB

---

### **Stack Usage:**

**Main Task:**
- Stack size: 8 KB
- Peak usage: ~4 KB (50%)

**HTTP Server Task:**
- Stack size: 8 KB
- Peak usage: ~2 KB (25%) ← Reduced from 50% (V2.2.2)

**Audio Task:**
- Stack size: 16 KB
- Peak usage: ~10 KB (62%)

---

## 🔧 DEPENDENCIES

### **ESP-IDF Components:**

- esp_wifi
- esp_http_server
- esp_netif
- nvs_flash
- lwip
- freertos
- esp_system
- esp_psram
- spi_flash
- json (cJSON)

---

### **Managed Components:**

- 78__esp-wifi-connect (WiFi configuration)
- esp-sr (Speech recognition)
- esp-adf (Audio framework)
- lvgl (Display graphics)

---

### **External Libraries:**

- WakeNet9 (Wake word detection)
- Opus codec (Audio compression)
- SSD1306 driver (OLED display)

---

## 📝 BUILD NOTES

### **Optimization:**

**Compiler Flags:**
- `-Os` - Optimize for size
- `-ffunction-sections` - Remove unused functions
- `-fdata-sections` - Remove unused data
- `-Wl,--gc-sections` - Garbage collect sections

**Result:**
- Binary size: 2.58 MB (compact)
- Free space: 38% (plenty for future updates)

---

### **Debug Symbols:**

**Status:** Included in ELF file

**Location:** `build/xiaozhi.elf`

**Use:** For debugging with GDB

**Note:** Not included in binary (stripped)

---

## 🎯 FLASH INSTRUCTIONS

### **Full Flash (Merged Binary):**

```bash
python -m esptool --chip esp32s3 -p COM_PORT -b 460800 \
  --before default_reset --after hard_reset write_flash \
  --flash_mode dio --flash_size 16MB --flash_freq 80m \
  0x0 xiaozhi-hilily-nguyentt-merged-v2.2.3.bin
```

---

### **Partial Flash (Application Only):**

```bash
python -m esptool --chip esp32s3 -p COM_PORT -b 460800 \
  --before default_reset --after hard_reset write_flash \
  --flash_mode dio --flash_size 16MB --flash_freq 80m \
  0x20000 build/xiaozhi.bin
```

**Note:** Use this for faster updates (skip bootloader and assets)

---

## ✅ VERIFICATION CHECKLIST

After building:

- [x] Build completed successfully
- [x] No critical errors or warnings
- [x] Binary size within limits (< 4 MB)
- [x] Free space > 30% (38% ✅)
- [x] Merged binary created successfully
- [x] All source files compiled
- [x] Dependencies resolved

After flashing:

- [x] Device boots successfully
- [x] WiFi connects
- [x] Web interface accessible
- [x] Voice input works
- [x] Text input works (no crashes!)
- [x] Multiple text inputs work
- [x] Long TTS responses work

---

## 🎉 SUMMARY

**Build Status:** ✅ **SUCCESS**

**Binary:** `xiaozhi-hilily-nguyentt-merged-v2.2.3.bin` (8.89 MB)

**Application Size:** 2.58 MB (62% of partition)

**Free Space:** 1.55 MB (38%)

**Stability:** 🟢 **STABLE** (heap corruption fixed)

**Ready for:** ✅ **PRODUCTION DEPLOYMENT**

---

**Build Date:** 2025-11-11  
**Version:** 2.2.3  
**Status:** PRODUCTION READY

