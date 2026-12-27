 
<div align="center">

<img width="100%" src="https://capsule-render.vercel.app/api?type=waving&color=0:050A18,40:003B5C,100:00D9FF&height=200&section=header&text=ESP32%20VOICE%20AI%20ASSISTANT&fontSize=32&fontColor=FFFFFF&fontAlignY=38&animation=fadeIn&desc=LISTEN%20%7C%20THINK%20%7C%20SPEAK&descAlignY=58&descSize=16"/>

[![Typing SVG](https://readme-typing-svg.demolab.com?font=Orbitron&weight=600&size=22&duration=2500&pause=900&color=00E5FF&center=true&vCenter=true&width=650&lines=Your+voice.+Your+AI.+Your+assistant.;Listening+to+your+voice...;Thinking+with+Artificial+Intelligence...;Generating+intelligent+responses...;Speaking+back+to+you!)](https://git.io/typing-svg)

<br/>

**An ESP32-powered voice assistant combining speech recognition, AI conversations, and voice synthesis.**

<br/>

![ESP32](https://img.shields.io/badge/ESP32-Microcontroller-00AEEF?style=for-the-badge&logo=espressif&logoColor=white)
![Arduino](https://img.shields.io/badge/Arduino-IDE-00979D?style=for-the-badge&logo=arduino&logoColor=white)
![C++](https://img.shields.io/badge/C%2B%2B-Programming-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![AI](https://img.shields.io/badge/Artificial_Intelligence-Enabled-8A2BE2?style=for-the-badge)

</div>

---

## 🧠 About The Project

What if a small microcontroller could listen to you, understand your words, think using AI, and respond with a voice?

This project transforms an **ESP32** into an interactive AI voice assistant.

Using an INMP441 microphone, the system captures voice input and sends it to Groq for speech recognition. The recognized text is processed by an AI model through OpenRouter. The generated response is converted into speech using Fish Audio and played through a MAX98357A amplifier and speaker.

The entire interaction runs through the ESP32 with an internet connection.

---

## ⚡ Key Features

| Feature | Description |
|---|---|
| 🎙️ Voice Input | Captures voice using an I2S microphone |
| 🧠 AI Intelligence | Generates intelligent responses using AI |
| ⚡ Speech Recognition | Converts speech into text using Groq Whisper |
| 🔊 Voice Output | Converts AI responses into audio |
| 📡 Wi-Fi Connectivity | Connects to online AI services |
| 💾 Audio Storage | Uses LittleFS for temporary audio storage |

---

## 🔄 How It Works

The assistant follows a simple voice-processing pipeline:

1. **Listen:** INMP441 captures the user's voice.
2. **Record:** ESP32 records the audio and stores it temporarily in LittleFS.
3. **Recognize:** Groq Whisper converts the recorded audio into text.
4. **Think:** OpenRouter processes the text and generates an AI response.
5. **Speak:** Fish Audio converts the response into speech.
6. **Output:** MAX98357A amplifies the audio and plays it through the speaker.

### Voice Processing Architecture

<div align="center">

<table>
<tr>
<td align="center">

<strong>🎙️ VOICE INPUT</strong><br/>
INMP441 Digital Microphone

</td>
</tr>
<tr><td align="center">⬇️</td></tr>
<tr>
<td align="center">

<strong>⚡ ESP32 PROCESSING</strong><br/>
Audio Capture · Voice Detection · LittleFS

</td>
</tr>
<tr><td align="center">⬇️</td></tr>
<tr>
<td align="center">

<strong>🧠 GROQ WHISPER</strong><br/>
Speech-to-Text Conversion

</td>
</tr>
<tr><td align="center">⬇️</td></tr>
<tr>
<td align="center">

<strong>🤖 OPENROUTER AI</strong><br/>
Intelligent Response Generation

</td>
</tr>
<tr><td align="center">⬇️</td></tr>
<tr>
<td align="center">

<strong>🔊 FISH AUDIO</strong><br/>
Text-to-Speech Generation

</td>
</tr>
<tr><td align="center">⬇️</td></tr>
<tr>
<td align="center">

<strong>🔈 AUDIO OUTPUT</strong><br/>
MAX98357A Amplifier + Speaker

</td>
</tr>
</table>

</div>

---

## 🛠️ Hardware Components

| Component | Function |
|---|---|
| ESP32 | Main microcontroller |
| INMP441 | Digital I2S microphone |
| MAX98357A | I2S audio amplifier |
| Speaker | Voice output |
| Wi-Fi | Internet connectivity |

---

## 🔌 Circuit Connections

### 🎙️ INMP441 – Microphone

| INMP441 Pin | ESP32 GPIO |
|---|---|
| VDD | 3.3V |
| GND | GND |
| SCK | GPIO 14 |
| WS | GPIO 27 |
| SD | GPIO 32 |
| L/R | GND |

### 🔊 MAX98357A – Speaker

| MAX98357A Pin | ESP32 Connection |
|---|---|
| VIN | Regulated 5V |
| GND | Common GND |
| BCLK | GPIO 26 |
| LRC | GPIO 25 |
| DIN | GPIO 22 |

---

## 💻 Technologies Used

<div align="center">

![Arduino](https://img.shields.io/badge/Arduino_IDE-00979D?style=flat-square&logo=arduino&logoColor=white)
![C++](https://img.shields.io/badge/C%2B%2B-00599C?style=flat-square&logo=cplusplus&logoColor=white)
![Groq](https://img.shields.io/badge/Groq-Whisper-orange?style=flat-square)
![OpenRouter](https://img.shields.io/badge/OpenRouter-AI-purple?style=flat-square)
![Fish Audio](https://img.shields.io/badge/Fish_Audio-TTS-blue?style=flat-square)
![LittleFS](https://img.shields.io/badge/LittleFS-Storage-green?style=flat-square)

</div>

| Technology | Purpose |
|---|---|
| Arduino IDE | Firmware development |
| ESP32 Arduino Core | Microcontroller programming |
| C++ | Embedded programming |
| Groq Whisper | Speech-to-text |
| OpenRouter | AI response generation |
| Fish Audio | Text-to-speech |
| LittleFS | Temporary audio storage |
| I2S | Digital audio communication |

---

## ⚙️ Getting Started

### Requirements

- ESP32 development board
- INMP441 microphone
- MAX98357A amplifier
- Speaker
- Wi-Fi connection
- Arduino IDE
- Required API credentials

### 1. Clone the repository

```bash
git clone https://github.com/YOUR-USERNAME/ESP32-Voice-AI-Assistant.git
```

### 2. Open the project

Open the `.ino` firmware file in Arduino IDE.

### 3. Configure credentials

Add your Wi-Fi credentials and API keys in your local configuration.

Required services:

- Groq API
- OpenRouter API
- Fish Audio API

### 4. Connect the hardware

Connect the microphone and speaker amplifier using the pin configuration above.

### 5. Upload the firmware

Select your ESP32 board, choose the correct COM port, and upload the firmware.

### 6. Start interacting

After connecting to Wi-Fi, the assistant can listen, process your voice, and respond through the speaker.

---

## 🔐 Security Notice

Never publish your actual Wi-Fi password or API keys.

- Keep credentials in a private `secrets.h` file.
- Add `secrets.h` to `.gitignore`.
- Provide a `secrets.example.h` containing placeholder values.
- Revoke and replace any credentials accidentally exposed in a public repository.

---

## 🚀 Future Improvements

- Wake-word detection
- Improved voice activity detection
- Faster speech processing
- More natural voice responses
- Noise reduction
- Offline voice commands
- Custom AI personalities

---

## 👨‍💻 Developer

<div align="center">

### ADHITHYAN VM

**Robotics | Embedded Systems | Artificial Intelligence**

Building intelligent systems by combining hardware, software, and creativity.

[![GitHub](https://img.shields.io/badge/GitHub-Profile-181717?style=for-the-badge&logo=github)](https://github.com/adhithyanvm94-hub)

<br/>

### ⭐ If you like this project, give it a star!

<img width="100%" src="https://capsule-render.vercel.app/api?type=waving&color=0:00D9FF,50:003B5C,100:050A18&height=120&section=footer"/>

</div>
