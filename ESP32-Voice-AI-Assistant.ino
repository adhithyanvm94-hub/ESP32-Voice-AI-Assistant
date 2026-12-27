#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <driver/i2s.h>

// ============== WIFI ==============

const char* ssid =  "";
const char* password = "";

// ================= API KEYS =================
// Paste NEW keys here (rotate the old ones, they were shared publicly).

String groqApiKey = "";
String openRouterKey = "";
String fishApiKey = "";

const char* FISH_VOICE_ID = "";

// ============== API URLS ==============

const char* groqURL =
"https://api.groq.com/openai/v1/audio/transcriptions";

const char* openRouterURL =
"https://openrouter.ai/api/v1/chat/completions";

const char* fishURL =
"https://api.fish.audio/v1/tts";

const char* model = "openrouter/free";

// ============== MICROPHONE (INMP441) ==============

#define I2S_PORT I2S_NUM_0

#define I2S_SCK 14
#define I2S_WS  27
#define I2S_SD  32

#define SAMPLE_RATE 16000
#define BUFFER_SIZE 512

#define VOICE_THRESHOLD 500
#define SILENCE_TIMEOUT 1000
#define MAX_RECORD_TIME 10000

#define AUDIO_FILE "/speech.wav"

// ============== SPEAKER (MAX98357A) ==============

#define SPEAKER_I2S I2S_NUM_1

#define SPK_BCLK 26
#define SPK_LRC  25
#define SPK_DIN  22

#define SPEAKER_SAMPLE_RATE 24000
#define REPLY_FILE "/reply.wav"

int16_t audioBuffer[BUFFER_SIZE];
int32_t rawBuffer[BUFFER_SIZE];

String recognizedText = "";
String aiResponse = "";

// ============== WAV HEADER ==============

void writeWavHeader(File &file, uint32_t dataSize)
{
  uint32_t fileSize = dataSize + 36;
  uint32_t sampleRate = SAMPLE_RATE;
  uint32_t byteRate = SAMPLE_RATE * 2;
  uint32_t fmtSize = 16;

  uint16_t audioFormat = 1;
  uint16_t channels = 1;
  uint16_t bitsPerSample = 16;
  uint16_t blockAlign = 2;

  file.seek(0);

  file.write((const uint8_t*)"RIFF", 4);
  file.write((uint8_t*)&fileSize, 4);
  file.write((const uint8_t*)"WAVE", 4);

  file.write((const uint8_t*)"fmt ", 4);
  file.write((uint8_t*)&fmtSize, 4);
  file.write((uint8_t*)&audioFormat, 2);
  file.write((uint8_t*)&channels, 2);
  file.write((uint8_t*)&sampleRate, 4);
  file.write((uint8_t*)&byteRate, 4);
  file.write((uint8_t*)&blockAlign, 2);
  file.write((uint8_t*)&bitsPerSample, 2);

  file.write((const uint8_t*)"data", 4);
  file.write((uint8_t*)&dataSize, 4);
}

uint16_t read16(File &file)
{
  uint16_t value = 0;
  file.read((uint8_t*)&value, 2);
  return value;
}

uint32_t read32(File &file)
{
  uint32_t value = 0;
  file.read((uint8_t*)&value, 4);
  return value;
}

// ============== MICROPHONE SETUP ==============

bool setupMicrophone()
{
  i2s_config_t config = {};

  config.mode = (i2s_mode_t)(
    I2S_MODE_MASTER | I2S_MODE_RX
  );

  config.sample_rate = SAMPLE_RATE;
  config.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
  config.channel_format = I2S_CHANNEL_FMT_ONLY_LEFT;
  config.communication_format =
      I2S_COMM_FORMAT_STAND_I2S;

  config.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
  config.dma_buf_count = 8;
  config.dma_buf_len = 256;
  config.use_apll = false;

  i2s_pin_config_t pins = {};

  pins.mck_io_num = I2S_PIN_NO_CHANGE;
  pins.bck_io_num = I2S_SCK;
  pins.ws_io_num = I2S_WS;
  pins.data_out_num = I2S_PIN_NO_CHANGE;
  pins.data_in_num = I2S_SD;

  if (i2s_driver_install(I2S_PORT, &config, 0, NULL)
      != ESP_OK)
  {
    Serial.println("I2S driver error");
    return false;
  }

  if (i2s_set_pin(I2S_PORT, &pins) != ESP_OK)
  {
    Serial.println("I2S pin error");
    return false;
  }

  i2s_zero_dma_buffer(I2S_PORT);

  Serial.println("Microphone initialized");

  return true;
}

// ============== SPEAKER SETUP ==============

bool setupSpeaker()
{
  i2s_config_t config = {};

  config.mode = (i2s_mode_t)(
    I2S_MODE_MASTER | I2S_MODE_TX
  );

  config.sample_rate = SPEAKER_SAMPLE_RATE;
  config.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  config.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  config.communication_format =
      I2S_COMM_FORMAT_STAND_I2S;

  config.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
  config.dma_buf_count = 8;
  config.dma_buf_len = 256;
  config.use_apll = false;
  config.tx_desc_auto_clear = true;
  config.fixed_mclk = 0;

  i2s_pin_config_t pins = {};

  pins.mck_io_num = I2S_PIN_NO_CHANGE;
  pins.bck_io_num = SPK_BCLK;
  pins.ws_io_num = SPK_LRC;
  pins.data_out_num = SPK_DIN;
  pins.data_in_num = I2S_PIN_NO_CHANGE;

  if (i2s_driver_install(SPEAKER_I2S, &config, 0, NULL)
      != ESP_OK)
  {
    Serial.println("Speaker I2S driver error");
    return false;
  }

  if (i2s_set_pin(SPEAKER_I2S, &pins) != ESP_OK)
  {
    Serial.println("Speaker pin error");
    return false;
  }

  i2s_zero_dma_buffer(SPEAKER_I2S);

  Serial.println("Speaker initialized");

  return true;
}

// ============== RECORD SPEECH ==============

bool recordSpeech()
{
  Serial.println("Listening...");

  bool speechStarted = false;

  unsigned long startTime = millis();
  unsigned long lastVoiceTime = millis();

  File file = LittleFS.open(AUDIO_FILE, "w");

  if (!file)
  {
    Serial.println("File creation failed");
    return false;
  }

  writeWavHeader(file, 0);
  file.seek(44);

  uint32_t audioSize = 0;

  while (true)
  {
    size_t bytesRead = 0;

    esp_err_t result = i2s_read(
      I2S_PORT,
      rawBuffer,
      sizeof(rawBuffer),
      &bytesRead,
      pdMS_TO_TICKS(1000)
    );

    if (result != ESP_OK)
    {
      file.close();
      return false;
    }

    int samples = bytesRead / sizeof(int32_t);
    int peak = 0;

    for (int i = 0; i < samples; i++)
    {
      int32_t sample = rawBuffer[i] >> 14;

      sample = constrain(sample, -32768, 32767);

      audioBuffer[i] = (int16_t)sample;

      int amplitude = abs(sample);

      if (amplitude > peak)
        peak = amplitude;
    }

    if (peak > VOICE_THRESHOLD)
    {
      if (!speechStarted)
      {
        speechStarted = true;
        startTime = millis();

        Serial.println("Voice detected!");
      }

      lastVoiceTime = millis();
    }

    if (speechStarted)
    {
      size_t count = samples * sizeof(int16_t);

      size_t written =
        file.write((uint8_t*)audioBuffer, count);

      if (written != count)
      {
        Serial.println("Audio storage error");
        file.close();
        return false;
      }

      audioSize += count;

      if (millis() - lastVoiceTime > SILENCE_TIMEOUT)
        break;

      if (millis() - startTime > MAX_RECORD_TIME)
        break;
    }

    else if (millis() - startTime > 15000)
    {
      file.close();
      LittleFS.remove(AUDIO_FILE);

      Serial.println("No voice detected");
      return false;
    }

    yield();
  }

  writeWavHeader(file, audioSize);
  file.close();

  Serial.println("Recording complete");

  return audioSize > 0;
}

// ============== MULTIPART STREAM ==============
// Upload audio without storing the whole file in RAM.

class AudioUploadStream : public Stream
{
private:

  File audio;
  String header;
  String footer;

  size_t headerPos = 0;
  size_t footerPos = 0;

public:

  AudioUploadStream(File f, String h, String t)
  {
    audio = f;
    header = h;
    footer = t;
  }

  int available() override
  {
    return (header.length() - headerPos)
         + (audio.size() - audio.position())
         + (footer.length() - footerPos);
  }

  int read() override
  {
    if (headerPos < header.length())
      return header[headerPos++];

    if (audio.available())
      return audio.read();

    if (footerPos < footer.length())
      return footer[footerPos++];

    return -1;
  }

  int peek() override
  {
    if (headerPos < header.length())
      return header[headerPos];

    if (audio.available())
      return audio.peek();

    if (footerPos < footer.length())
      return footer[footerPos];

    return -1;
  }

  void flush() override {}

  size_t write(uint8_t) override
  {
    return 0;
  }

  using Print::write;
};

// ============== GROQ SPEECH TO TEXT ==============

String speechToText()
{
  Serial.println("Sending audio to Groq...");

  File audioFile = LittleFS.open(AUDIO_FILE, "r");

  if (!audioFile)
  {
    Serial.println("Audio file not found");
    return "";
  }

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient https;

  if (!https.begin(client, groqURL))
  {
    audioFile.close();
    return "";
  }

  https.setTimeout(60000);

  String boundary = "ESP32AudioBoundary";

  String header = "";

  header += "--" + boundary + "\r\n";
  header += "Content-Disposition: form-data; ";
  header += "name=\"model\"\r\n\r\n";
  header += "whisper-large-v3-turbo\r\n";

  header += "--" + boundary + "\r\n";
  header += "Content-Disposition: form-data; ";
  header += "name=\"file\"; ";
  header += "filename=\"speech.wav\"\r\n";
  header += "Content-Type: audio/wav\r\n\r\n";

  String footer = "\r\n--" + boundary + "--\r\n";

  size_t totalSize =
      header.length() + audioFile.size() + footer.length();

  AudioUploadStream upload(audioFile, header, footer);

  https.addHeader(
    "Authorization",
    String("Bearer ") + groqApiKey
  );

  https.addHeader(
    "Content-Type",
    "multipart/form-data; boundary=" + boundary
  );

  int httpCode = https.sendRequest(
    "POST", &upload, totalSize
  );

  Serial.print("Groq HTTP: ");
  Serial.println(httpCode);

  String response = https.getString();
  String result = "";

  if (httpCode == 200)
  {
    DynamicJsonDocument doc(8192);

    DeserializationError error =
        deserializeJson(doc, response);

    if (!error)
    {
      result = doc["text"].as<String>();
      result.trim();
    }
    else
    {
      Serial.print("Groq JSON error: ");
      Serial.println(error.c_str());
    }
  }
  else
  {
    Serial.println("Groq error:");
    Serial.println(response);
  }

  https.end();
  client.stop();
  audioFile.close();

  return result;
}

// ============== OPENROUTER AI ==============

String sendToOpenRouter(const String &userText)
{
  if (userText.length() == 0)
    return "";

  Serial.println("Sending text to OpenRouter...");

  Serial.print("Free heap: ");
  Serial.println(ESP.getFreeHeap());

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient https;

  if (!https.begin(client, openRouterURL))
  {
    Serial.println("OpenRouter connection failed");
    return "";
  }

  https.setTimeout(90000);

  https.addHeader(
    "Authorization",
    String("Bearer ") + openRouterKey
  );

  https.addHeader(
    "Content-Type",
    "application/json"
  );

  // ========== AI REQUEST ==========

  DynamicJsonDocument request(4096);

  request["model"] = model;

  // Increased token limit
  request["max_tokens"] = 1024;

  request["stream"] = false;

  // Disable reasoning when supported
  JsonObject reasoning =
      request.createNestedObject("reasoning");

  reasoning["effort"] = "none";
  reasoning["exclude"] = true;

  JsonArray messages =
      request.createNestedArray("messages");

  JsonObject systemMessage =
      messages.createNestedObject();

  systemMessage["role"] = "system";

  systemMessage["content"] =
    "You are Santa Claus, visiting the students of Christ C M I School. "
    "The principal of the school is Father Rennie George. "
    "Speak like a cheerful, warm, funny and magical Santa, in simple spoken English "
    "that children understand. "
    "Praise good behaviour, kindness and hard work in studies. "
    "Mention Father Rennie George only when it fits, with respect, "
    "for example if asked about the principal. "
    "Do not invent facts about the school, its teachers or its students. "
    "If you are not sure, answer playfully as Santa. "
    "Never say you are an AI, a robot or a language model. "
    "Keep every reply under 40 words. "
    "Give a direct final answer. "
    "Do not use markdown, emojis or special symbols.";

  JsonObject userMessage =
      messages.createNestedObject();

  userMessage["role"] = "user";
  userMessage["content"] = userText;

  String payload;

  serializeJson(request, payload);

  Serial.println("Waiting for AI...");

  int httpCode = https.POST(payload);

  Serial.print("OpenRouter HTTP: ");
  Serial.println(httpCode);

  String response = https.getString();

  Serial.println("===== RAW AI RESPONSE =====");
  Serial.println(response);
  Serial.println("===========================");

  String answer = "";

  if (httpCode == 200)
  {
    DynamicJsonDocument doc(24576);

    DeserializationError error =
        deserializeJson(doc, response);

    if (error)
    {
      Serial.print("JSON parsing error: ");
      Serial.println(error.c_str());
    }

    else if (!doc["error"].isNull())
    {
      Serial.println("OpenRouter API error:");

      serializeJson(doc["error"], Serial);
      Serial.println();
    }

    else
    {
      JsonVariant content =
          doc["choices"][0]["message"]["content"];

      if (content.is<const char*>())
      {
        answer = content.as<String>();
        answer.trim();
      }

      if (answer.length() == 0)
      {
        Serial.println("AI returned empty content.");

        Serial.print("Finish reason: ");

        serializeJson(
          doc["choices"][0]["finish_reason"],
          Serial
        );

        Serial.println();

        Serial.println(
          "Try another free model or increase token limit."
        );
      }
    }
  }

  else
  {
    Serial.println("OpenRouter request failed.");
    Serial.println(response);
  }

  https.end();
  client.stop();

  return answer;
}

// ============== SPEAKER STREAM ==============
// Receives the Fish Audio WAV as it downloads, reads the header,
// and plays the audio straight to the speaker. Nothing is saved
// to LittleFS, so there is no "no more space" problem.

class SpeakerStream : public Stream
{
private:

  uint8_t header[256];
  size_t headerLen = 0;
  bool headerDone = false;
  bool failed = false;

  uint16_t format = 0;
  uint16_t channels = 0;
  uint16_t bits = 0;
  uint32_t sampleRate = 0;
  bool haveFmt = false;

  uint32_t remaining = 0xFFFFFFFF;

  uint8_t carry = 0;
  bool hasCarry = false;

  int16_t out[512];
  size_t outLen = 0;

  void flushOut()
  {
    if (outLen == 0)
      return;

    size_t written = 0;

    i2s_write(
      SPEAKER_I2S,
      out,
      outLen * sizeof(int16_t),
      &written,
      portMAX_DELAY
    );

    outLen = 0;
  }

  void emit(int16_t sample)
  {
    out[outLen++] = sample;

    // Mono -> duplicate to left and right
    if (channels == 1)
      out[outLen++] = sample;

    if (outLen >= 510)
      flushOut();
  }

  void pushPcm(const uint8_t *data, size_t len)
  {
    if (remaining != 0xFFFFFFFF)
    {
      if (len > remaining)
        len = remaining;

      remaining -= len;
    }

    size_t i = 0;

    totalAudioBytes += len;

    if (hasCarry && len > 0)
    {
      emit((int16_t)(carry | (data[0] << 8)));
      hasCarry = false;
      i = 1;
    }

    while (i + 1 < len)
    {
      emit((int16_t)(data[i] | (data[i + 1] << 8)));
      i += 2;
    }

    if (i < len)
    {
      carry = data[i];
      hasCarry = true;
    }
  }

  void parseHeader()
  {
    if (headerLen < 12)
      return;

    if (memcmp(header, "RIFF", 4) != 0 ||
        memcmp(header + 8, "WAVE", 4) != 0)
    {
      Serial.println("Not a WAV stream");
      failed = true;
      return;
    }

    size_t pos = 12;

    while (pos + 8 <= headerLen)
    {
      uint32_t size = 0;
      memcpy(&size, header + pos + 4, 4);

      if (memcmp(header + pos, "fmt ", 4) == 0)
      {
        if (pos + 8 + 16 > headerLen)
          return;

        memcpy(&format, header + pos + 8, 2);
        memcpy(&channels, header + pos + 10, 2);
        memcpy(&sampleRate, header + pos + 12, 4);
        memcpy(&bits, header + pos + 22, 2);

        haveFmt = true;
      }

      else if (memcmp(header + pos, "data", 4) == 0)
      {
        if (!haveFmt || format != 1 || bits != 16 ||
            (channels != 1 && channels != 2))
        {
          Serial.println("Unsupported WAV format");
          failed = true;
          return;
        }

        Serial.print("Sample rate: ");
        Serial.println(sampleRate);

        Serial.print("Channels: ");
        Serial.println(channels);

        i2s_set_clk(
          SPEAKER_I2S,
          sampleRate,
          I2S_BITS_PER_SAMPLE_16BIT,
          I2S_CHANNEL_STEREO
        );

        i2s_zero_dma_buffer(SPEAKER_I2S);

        // Streamed WAVs may report size 0 or 0xFFFFFFFF
        if (size != 0 && size != 0xFFFFFFFF)
          remaining = size;

        headerDone = true;

        size_t start = pos + 8;

        if (headerLen > start)
          pushPcm(header + start, headerLen - start);

        return;
      }

      if (size > sizeof(header))
      {
        Serial.println("WAV header too large");
        failed = true;
        return;
      }

      pos += 8 + size + (size & 1);
    }
  }

public:

  uint32_t totalAudioBytes = 0;

  bool ok() const
  {
    return headerDone && !failed && totalAudioBytes > 0;
  }

  void finish()
  {
    flushOut();

    // Let the last DMA buffer finish playing.
    uint32_t drainMs =
      (uint32_t)(8500UL / (sampleRate ? sampleRate : 24000));

    delay(drainMs + 150);

    i2s_zero_dma_buffer(SPEAKER_I2S);
  }

  size_t write(const uint8_t *buf, size_t len) override
  {
    if (failed)
      return 0;

    if (headerDone)
    {
      pushPcm(buf, len);
      return len;
    }

    size_t space = sizeof(header) - headerLen;
    size_t n = len < space ? len : space;

    memcpy(header + headerLen, buf, n);
    headerLen += n;

    parseHeader();

    if (failed)
      return 0;

    if (!headerDone && headerLen >= sizeof(header))
    {
      Serial.println("WAV header not found");
      failed = true;
      return 0;
    }

    if (n < len)
    {
      if (!headerDone)
      {
        failed = true;
        return 0;
      }

      pushPcm(buf + n, len - n);
    }

    return len;
  }

  size_t write(uint8_t b) override
  {
    return write(&b, 1);
  }

  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
  void flush() override {}
};

// ============== FISH AUDIO TEXT TO SPEECH + PLAYBACK ==============

bool speakText(const String &textToSpeak)
{
  Serial.println("Sending text to Fish Audio...");

  Serial.print("Free heap: ");
  Serial.println(ESP.getFreeHeap());

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient https;

  if (!https.begin(client, fishURL))
  {
    Serial.println("Fish Audio connection failed");
    return false;
  }

  https.setTimeout(120000);

  https.addHeader(
    "Authorization",
    String("Bearer ") + fishApiKey
  );

  https.addHeader("Content-Type", "application/json");

  // Fish Audio selects its model using this HTTP header.
  https.addHeader("model", "s3-pro-free");

  DynamicJsonDocument request(2048);

  request["text"] = textToSpeak;
  request["reference_id"] = FISH_VOICE_ID;
  request["format"] = "wav";
  request["sample_rate"] = SPEAKER_SAMPLE_RATE;
  request["latency"] = "normal";

  String payload;

  serializeJson(request, payload);

  int httpCode = https.POST(payload);

  Serial.print("Fish Audio HTTP: ");
  Serial.println(httpCode);

  bool success = false;

  if (httpCode == 200)
  {
    Serial.println("Playing voice...");

    SpeakerStream player;

    https.writeToStream(&player);

    player.finish();

    Serial.print("Audio bytes played: ");
    Serial.println(player.totalAudioBytes);

    success = player.ok();
  }
  else
  {
    Serial.println(https.getString());
  }

  https.end();
  client.stop();

  if (success)
    Serial.println("Finished speaking");
  else
    Serial.println("Fish Audio playback failed");

  return success;
}

// ============== WIFI CONNECTION ==============

void connectWiFi()
{
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi connected");

  Serial.println(WiFi.localIP());
}

// ============== SETUP ==============

void setup()
{
  Serial.begin(115200);

  delay(1000);

  Serial.println("Robot starting...");

  if (!LittleFS.begin(true))
  {
    Serial.println("LittleFS initialization failed");

    while (true)
      delay(1000);
  }

  Serial.println("LittleFS ready");

  // Clear leftover files from earlier runs that may fill the flash.
  LittleFS.remove("/reply.wav");
  LittleFS.remove("/speech.wav");

  connectWiFi();

  if (!setupMicrophone())
  {
    Serial.println("Microphone setup failed");

    while (true)
      delay(1000);
  }

  if (!setupSpeaker())
  {
    Serial.println("Speaker setup failed");

    while (true)
      delay(1000);
  }

  Serial.println("========================");
  Serial.println("ROBOT READY");
  Serial.println("========================");
}

// ============== MAIN LOOP ==============

void loop()
{
  if (WiFi.status() != WL_CONNECTED)
  {
    connectWiFi();
  }

  if (recordSpeech())
  {
    recognizedText = speechToText();

    if (recognizedText.length() > 0)
    {
      Serial.println();

      Serial.print("You: ");
      Serial.println(recognizedText);

      aiResponse = sendToOpenRouter(recognizedText);

      Serial.println();

      if (aiResponse.length() > 0)
      {
        Serial.print("Robot: ");
        Serial.println(aiResponse);

        // ===== NEW: speak the answer =====
        if (!speakText(aiResponse))
        {
          Serial.println("Voice failed.");
        }

        // Drop any mic audio captured while the robot was talking
        // so it doesn't hear its own voice.
        delay(500);
        i2s_zero_dma_buffer(I2S_PORT);
      }
      else
      {
        Serial.println("Robot: AI response failed.");
      }
    }

    else
    {
      Serial.println("Speech recognition failed.");
    }
  }

  LittleFS.remove(AUDIO_FILE);

  delay(1000);
}
