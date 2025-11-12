# DOCUMENTATION INDEX - FIRMWARE V2.2.3

**Version:** 2.2.3  
**Release Date:** 2025-11-11  
**Status:** PRODUCTION READY - STABLE

---

## 📚 QUICK START

**New to this firmware?** Start here:

1. **[README.md](README.md)** - Overview, features, and quick start guide
2. **[PACKAGE_SUMMARY.txt](PACKAGE_SUMMARY.txt)** - Quick summary of the package
3. **Flash firmware** - See [Flash Instructions](#flash-instructions) below

---

## 🗂️ DOCUMENTATION STRUCTURE

### **📄 Main Documentation (Root Directory)**

| File | Description | When to Read |
|------|-------------|--------------|
| **[README.md](README.md)** | Complete overview, features, flash instructions | ⭐ **START HERE** |
| **[CHANGELOG.md](CHANGELOG.md)** | Version history (V2.2 → V2.2.3) | When comparing versions |
| **[BUILD_INFO.md](BUILD_INFO.md)** | Build details, binary sizes, dependencies | When rebuilding firmware |
| **[PACKAGE_SUMMARY.txt](PACKAGE_SUMMARY.txt)** | Quick summary (text format) | For quick reference |
| **[DIRECTORY_TREE.txt](DIRECTORY_TREE.txt)** | Full directory tree | When exploring package |
| **[INDEX.md](INDEX.md)** | This file - Documentation index | When navigating docs |

---

### **📖 Technical Documentation (`docs/` Directory)**

| File | Description | When to Read |
|------|-------------|--------------|
| **[BUGFIX_V2.2.3_HEAP_CORRUPTION.md](docs/BUGFIX_V2.2.3_HEAP_CORRUPTION.md)** | Critical heap corruption fix details | ⚠️ **CRITICAL** - Understanding the crash bug |
| **[FIRMWARE_V2.2.2_RELEASE_NOTES.md](docs/FIRMWARE_V2.2.2_RELEASE_NOTES.md)** | V2.2.2 release notes (inactivity timeout) | Understanding V2.2.2 features |
| **[CHANGELOG_V2.2.2.md](docs/CHANGELOG_V2.2.2.md)** | V2.2.2 detailed changelog | Comparing V2.2.1 vs V2.2.2 |
| **[SERVER_PROTOCOL_RULES.md](docs/SERVER_PROTOCOL_RULES.md)** | Server protocol documentation | Implementing server integration |
| **[TEXT_INPUT_TEST_PLAN.md](docs/TEXT_INPUT_TEST_PLAN.md)** | Text input testing guide | Testing text input feature |

---

### **💻 Source Code (`source_code/` Directory)**

| File | Description | Lines Changed |
|------|-------------|---------------|
| **[main/application.cc](source_code/main/application.cc)** | Application logic, timeout handling | 424-427, 514-517, 665-680, 965-973 |
| **[main/application.h](source_code/main/application.h)** | Application header | 89 |
| **[main/protocols/protocol.cc](source_code/main/protocols/protocol.cc)** | Text Mode Flow protocol | 87-177 |
| **[managed_components/.../text_input.html](source_code/managed_components/78__esp-wifi-connect/assets/text_input.html)** | Web interface (2000 chars limit) | 245, 249 |
| **[managed_components/.../wifi_configuration_ap.cc](source_code/managed_components/78__esp-wifi-connect/wifi_configuration_ap.cc)** | HTTP handler (HEAP FIX!) | 855-928 |

---

## 🎯 READING GUIDE BY USE CASE

### **Use Case 1: I want to flash the firmware**

**Read:**
1. [README.md](README.md) - Section "Flash Instructions"
2. [PACKAGE_SUMMARY.txt](PACKAGE_SUMMARY.txt) - Section "Flash Instructions"

**Command:**
```bash
python -m esptool --chip esp32s3 -p COM_PORT -b 460800 \
  --before default_reset --after hard_reset write_flash \
  --flash_mode dio --flash_size 16MB --flash_freq 80m \
  0x0 xiaozhi-hilily-nguyentt-merged-v2.2.3.bin
```

---

### **Use Case 2: I'm upgrading from V2.2.2 (CRITICAL!)**

**Read:**
1. [docs/BUGFIX_V2.2.3_HEAP_CORRUPTION.md](docs/BUGFIX_V2.2.3_HEAP_CORRUPTION.md) - **MUST READ!**
2. [CHANGELOG.md](CHANGELOG.md) - Section "V2.2.3"
3. [README.md](README.md) - Section "Critical Fix"

**Why upgrade?**
- V2.2.2 has critical crash bug (device reboots when sending text input)
- V2.2.3 fixes heap corruption issue
- **MANDATORY UPGRADE!**

---

### **Use Case 3: I want to understand what changed from V2.2**

**Read in order:**
1. [CHANGELOG.md](CHANGELOG.md) - Complete version history
2. [docs/FIRMWARE_V2.2.2_RELEASE_NOTES.md](docs/FIRMWARE_V2.2.2_RELEASE_NOTES.md) - V2.2.2 features
3. [docs/BUGFIX_V2.2.3_HEAP_CORRUPTION.md](docs/BUGFIX_V2.2.3_HEAP_CORRUPTION.md) - V2.2.3 fix

**Summary:**
- V2.2 → V2.2.1: TTS timeout counter fix
- V2.2.1 → V2.2.2: Inactivity timeout + increased text limit
- V2.2.2 → V2.2.3: **CRITICAL heap corruption fix**

---

### **Use Case 4: I want to rebuild the firmware**

**Read:**
1. [BUILD_INFO.md](BUILD_INFO.md) - Build environment and commands
2. [source_code/](source_code/) - Modified source files

**Steps:**
1. Copy source files from `source_code/` to main project
2. Run `idf.py build`
3. Create merged binary (see BUILD_INFO.md)

---

### **Use Case 5: I want to test text input feature**

**Read:**
1. [docs/TEXT_INPUT_TEST_PLAN.md](docs/TEXT_INPUT_TEST_PLAN.md) - Testing guide
2. [README.md](README.md) - Section "Test Results"
3. [docs/SERVER_PROTOCOL_RULES.md](docs/SERVER_PROTOCOL_RULES.md) - Protocol details

**Test Cases:**
- Text input after boot
- Text input after wake up (CRITICAL!)
- Multiple consecutive inputs
- Long text (1500 chars)

---

### **Use Case 6: I want to understand the server protocol**

**Read:**
1. [docs/SERVER_PROTOCOL_RULES.md](docs/SERVER_PROTOCOL_RULES.md) - **PRIMARY REFERENCE**
2. [source_code/main/protocols/protocol.cc](source_code/main/protocols/protocol.cc) - Implementation

**Key Concepts:**
- Text Mode Flow: `{"type":"listen","state":"detect","text":"..."}`
- Voice Mode Flow: wake word → audio frames → STT → TTS
- Timeout logic: 5 seconds of inactivity

---

### **Use Case 7: I'm debugging a crash or issue**

**Read:**
1. [docs/BUGFIX_V2.2.3_HEAP_CORRUPTION.md](docs/BUGFIX_V2.2.3_HEAP_CORRUPTION.md) - Known crash bug
2. [README.md](README.md) - Section "Known Limitations"
3. [BUILD_INFO.md](BUILD_INFO.md) - Memory usage

**Common Issues:**
- Device crash after text input → Upgrade to V2.2.3!
- Timeout after 5 seconds → Check server is sending data
- "Content too long" error → Text > 2000 chars

---

## 🔍 DETAILED DOCUMENTATION BREAKDOWN

### **1. README.md**

**Sections:**
- Overview
- Critical Fix (V2.2.3)
- Features
- Bugs Fixed
- Changes from V2.2
- Comparison Table
- Flash Instructions
- Test Results
- Build Information
- Documentation Links
- Directory Structure
- Use Cases
- Known Limitations
- Support

**Length:** ~300 lines

**Best for:** Complete overview and quick start

---

### **2. CHANGELOG.md**

**Sections:**
- V2.2.3 (Critical heap corruption fix)
- V2.2.2 (Inactivity timeout + increased text limit)
- V2.2.1 (TTS timeout counter fix)
- V2.2 (Hybrid mode implementation)
- Version Comparison Table
- Upgrade Path
- Migration Notes
- Future Roadmap

**Length:** ~300 lines

**Best for:** Understanding version history and changes

---

### **3. BUILD_INFO.md**

**Sections:**
- Binary Information
- Build Environment
- Partition Table
- Build Command
- Build Output
- Code Changes
- Build Verification
- Memory Usage
- Dependencies
- Flash Instructions

**Length:** ~300 lines

**Best for:** Rebuilding firmware and understanding build process

---

### **4. docs/BUGFIX_V2.2.3_HEAP_CORRUPTION.md**

**Sections:**
- Bug Description
- Timeline of the Bug
- Root Cause Analysis
- Solution
- Changes Summary
- Test Results
- Memory Analysis
- Why This Fix Works
- Lessons Learned

**Length:** ~300 lines

**Best for:** Understanding the critical crash bug and fix

---

### **5. docs/FIRMWARE_V2.2.2_RELEASE_NOTES.md**

**Sections:**
- Major Improvements (Inactivity timeout, increased text limit)
- Technical Changes
- Comparison Table
- Test Plan
- Build Information

**Length:** ~300 lines

**Best for:** Understanding V2.2.2 features

---

### **6. docs/SERVER_PROTOCOL_RULES.md**

**Sections:**
- Protocol Overview
- Text Mode Flow
- Voice Mode Flow
- Message Formats
- State Machine
- Error Handling

**Best for:** Implementing server integration

---

### **7. docs/TEXT_INPUT_TEST_PLAN.md**

**Sections:**
- Test Cases
- Expected Logs
- Troubleshooting
- Known Issues

**Best for:** Testing text input feature

---

## 📊 DOCUMENTATION STATISTICS

| Category | Files | Total Lines |
|----------|-------|-------------|
| **Main Documentation** | 6 files | ~1,200 lines |
| **Technical Documentation** | 5 files | ~1,500 lines |
| **Source Code** | 5 files | ~3,000 lines |
| **TOTAL** | 16 files | ~5,700 lines |

---

## ✅ RECOMMENDED READING ORDER

### **For New Users:**

1. [README.md](README.md) - Overview
2. [PACKAGE_SUMMARY.txt](PACKAGE_SUMMARY.txt) - Quick summary
3. Flash firmware (see README.md)
4. [docs/TEXT_INPUT_TEST_PLAN.md](docs/TEXT_INPUT_TEST_PLAN.md) - Test the device

---

### **For Developers:**

1. [CHANGELOG.md](CHANGELOG.md) - Version history
2. [docs/BUGFIX_V2.2.3_HEAP_CORRUPTION.md](docs/BUGFIX_V2.2.3_HEAP_CORRUPTION.md) - Critical fix
3. [BUILD_INFO.md](BUILD_INFO.md) - Build process
4. [source_code/](source_code/) - Implementation details
5. [docs/SERVER_PROTOCOL_RULES.md](docs/SERVER_PROTOCOL_RULES.md) - Protocol

---

### **For Troubleshooting:**

1. [docs/BUGFIX_V2.2.3_HEAP_CORRUPTION.md](docs/BUGFIX_V2.2.3_HEAP_CORRUPTION.md) - Known crash bug
2. [README.md](README.md) - Known limitations
3. [docs/TEXT_INPUT_TEST_PLAN.md](docs/TEXT_INPUT_TEST_PLAN.md) - Test cases

---

## 🎉 SUMMARY

**Total Documentation:** 16 files, ~5,700 lines

**Start Here:** [README.md](README.md)

**Critical Read:** [docs/BUGFIX_V2.2.3_HEAP_CORRUPTION.md](docs/BUGFIX_V2.2.3_HEAP_CORRUPTION.md)

**Quick Reference:** [PACKAGE_SUMMARY.txt](PACKAGE_SUMMARY.txt)

---

**Version:** 2.2.3  
**Status:** PRODUCTION READY - STABLE  
**Last Updated:** 2025-11-11

