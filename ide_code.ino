#include <WiFi.h>
#include <HTTPClient.h>
#include <driver/i2s.h>

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>

// =====================================================
// WIFI
// =====================================================

const char* WIFI_SSID = "Rithish";
const char* WIFI_PASSWORD = "Krk_0007";

const char* WAV_URL = "http://10.19.197.158:8000/audio.wav";

// =====================================================
// SPEAKER PINS
// =====================================================

#define AMP_EN     4
#define AUDIO_EN   18

#define I2S_MCLK   0
#define I2S_BCLK   26
#define I2S_WS     19
#define I2S_DATA   23

// =====================================================
// MICROPHONE PINS
// =====================================================

#define MIC_PORT I2S_NUM_1

#define MIC_BCLK 16
#define MIC_WS   17
#define MIC_DIN  36

// =====================================================
// AUDIO SETTINGS
// =====================================================

#define SAMPLE_RATE     16000
#define RECORD_SECONDS  1
#define TOTAL_SAMPLES   (SAMPLE_RATE * RECORD_SECONDS)

#define CHUNK_SAMPLES   512

// =====================================================
// GLOBAL VARIABLES
// =====================================================

typedef struct {

  int16_t samples[CHUNK_SAMPLES];
  int sampleCount;

} AudioChunk;

QueueHandle_t audioQueue;

int16_t recordBuffer[CHUNK_SAMPLES];

volatile bool recording = false;


// =====================================================
// FUNCTION PROTOTYPES
// =====================================================

void setupI2S();
void setupMic();

void legacyRecordAudio(int seconds);

void startRecording();
void uploadChunk(int samples);
void finishRecording();

void playWavFromURL();

void recordTask(void *pvParameters);
void uploadTask(void *pvParameters);

// =====================================================
// SPEAKER I2S
// =====================================================

void setupI2S() {

  i2s_config_t cfg = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate = 24000,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = 0,
    .dma_buf_count = 8,
    .dma_buf_len = 256,
    .use_apll = true,
    .tx_desc_auto_clear = true,
    .fixed_mclk = 12288000
  };

  i2s_pin_config_t pins = {

    .mck_io_num = I2S_MCLK,
    .bck_io_num = I2S_BCLK,
    .ws_io_num = I2S_WS,
    .data_out_num = I2S_DATA,
    .data_in_num = I2S_PIN_NO_CHANGE

  };

  i2s_driver_install(I2S_NUM_0, &cfg, 0, NULL);
  i2s_set_pin(I2S_NUM_0, &pins);
  i2s_zero_dma_buffer(I2S_NUM_0);

}

// =====================================================
// MICROPHONE I2S
// =====================================================

void setupMic() {

  i2s_config_t config = {

    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
    .sample_rate = SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = 0,
    .dma_buf_count = 8,
    .dma_buf_len = 256,
    .use_apll = false,
    .tx_desc_auto_clear = false,
    .fixed_mclk = 0

  };

  i2s_pin_config_t pins = {

    .mck_io_num = I2S_PIN_NO_CHANGE,
    .bck_io_num = MIC_BCLK,
    .ws_io_num = MIC_WS,
    .data_out_num = I2S_PIN_NO_CHANGE,
    .data_in_num = MIC_DIN

  };

  i2s_driver_install(MIC_PORT, &config, 0, NULL);
  i2s_set_pin(MIC_PORT, &pins);

  Serial.println("Microphone Ready");

}

// =====================================================
// LEGACY RECORDING (Temporary)
// =====================================================

void legacyRecordAudio(int seconds) {

  int32_t sample;
  size_t bytesRead;

  Serial.println("Recording in 2 seconds...");
  delay(500);

  Serial.println("Speak!");

  int samplesInChunk = 0;

  unsigned long startTime = millis();

  while (millis() - startTime < (seconds * 1000)) {

    i2s_read(
      MIC_PORT,
      &sample,
      sizeof(sample),
      &bytesRead,
      portMAX_DELAY
    );

    sample >>= 14;

    if (sample > 32767) sample = 32767;
    if (sample < -32768) sample = -32768;

    recordBuffer[samplesInChunk++] = (int16_t)sample;

    if (samplesInChunk == CHUNK_SAMPLES) {

      uploadChunk(CHUNK_SAMPLES);

      samplesInChunk = 0;

    }
  }

  // Upload remaining samples
  if (samplesInChunk > 0) {
    uploadChunk(samplesInChunk);
  }

  Serial.println("Recording Complete");
}
// =====================================================
// FLASK COMMUNICATION
// =====================================================

void startRecording() {

  HTTPClient http;

  http.begin("http://10.19.197.158:8000/start_recording");

  int code = http.POST("");

  Serial.print("Start Recording : ");
  Serial.println(code);

  http.end();
}

void uploadChunk(int samples) {

  HTTPClient http;

  http.begin("http://10.19.197.158:8000/audio_chunk");
  http.addHeader("Content-Type", "application/octet-stream");

  int code = http.POST(
      (uint8_t*)recordBuffer,
      samples * sizeof(int16_t)
  );

  Serial.print("Chunk Upload : ");
  Serial.println(code);

  http.end();
}

void finishRecording() {

  HTTPClient http;

  http.begin("http://10.19.197.158:8000/finish_recording");

  int code = http.POST("");

  Serial.print("Finish Recording : ");
  Serial.println(code);

  http.end();
}

// =====================================================
// AUDIO PLAYBACK
// =====================================================

void playWavFromURL() {

  HTTPClient http;

  Serial.println("Connecting to TTS Server...");
  http.begin(WAV_URL);

  int code = http.GET();

  Serial.print("HTTP Code : ");
  Serial.println(code);

  if (code != 200) {

    Serial.println("Download Failed");
    http.end();
    return;

  }

  WiFiClient *stream = http.getStreamPtr();

  uint8_t header[44];
  int got = 0;

  while (got < 44) {

    if (stream->available()) {

      header[got++] = stream->read();

    }

  }

  Serial.println("Playing...");

  uint8_t mono[512];
  int16_t stereo[512];

  while (http.connected() || stream->available()) {

    if (!stream->available()) {

      delay(1);
      continue;

    }

    int len = stream->readBytes(mono, sizeof(mono));

    int stereoSamples = 0;

    for (int i = 0; i < len - 1; i += 2) {

      int16_t sample =
          (int16_t)((mono[i + 1] << 8) | mono[i]);

      stereo[stereoSamples++] = sample;
      stereo[stereoSamples++] = sample;

    }

    size_t written;

    i2s_write(
        I2S_NUM_0,
        stereo,
        stereoSamples * sizeof(int16_t),
        &written,
        portMAX_DELAY
    );

  }

  Serial.println("Playback Finished");

  http.end();

}

// =====================================================
// FREERTOS TASKS
// =====================================================

void recordTask(void *pvParameters) {

  int32_t sample;
  size_t bytesRead;

  AudioChunk chunk;

  while (1) {

    if (!recording) {
      vTaskDelay(pdMS_TO_TICKS(10));
      continue;
    }

    while (recording) {

      chunk.sampleCount = 0;

      while (chunk.sampleCount < CHUNK_SAMPLES && recording) {

        i2s_read(
          MIC_PORT,
          &sample,
          sizeof(sample),
          &bytesRead,
          portMAX_DELAY
        );

        sample >>= 14;

        if (sample > 32767) sample = 32767;
        if (sample < -32768) sample = -32768;

        chunk.samples[chunk.sampleCount++] = (int16_t)sample;
      }

      if (chunk.sampleCount > 0) {
        xQueueSend(audioQueue, &chunk, portMAX_DELAY);
      }

    }

  }
}

void uploadTask(void *pvParameters) {

  AudioChunk chunk;

  while (1) {

    if (xQueueReceive(audioQueue, &chunk, portMAX_DELAY) == pdTRUE) {

      HTTPClient http;

      http.begin("http://10.19.197.158:8000/audio_chunk");
      http.addHeader("Content-Type", "application/octet-stream");

      int code = http.POST(
          (uint8_t*)chunk.samples,
          chunk.sampleCount * sizeof(int16_t)
      );

      Serial.print("Chunk Uploaded : ");
      Serial.println(code);

      http.end();

    }

  }

}

// =====================================================
// SETUP
// =====================================================

void setup() {

  Serial.begin(115200);

  pinMode(AMP_EN, OUTPUT);
  digitalWrite(AMP_EN, HIGH);

  pinMode(AUDIO_EN, OUTPUT);
  digitalWrite(AUDIO_EN, HIGH);

  setupI2S();
  setupMic();

  audioQueue = xQueueCreate(8, sizeof(AudioChunk));

  if (audioQueue == NULL) {

    Serial.println("Queue Creation Failed");

    while (1);

  }

  Serial.println("Connecting WiFi...");

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (WiFi.status() != WL_CONNECTED) {

    delay(500);
    Serial.print(".");

  }

  Serial.println();
  Serial.print("ESP32 IP : ");
  Serial.println(WiFi.localIP());

  // xTaskCreatePinnedToCore(
  //     recordTask,
  //     "RecordTask",
  //     4096,
  //     NULL,
  //     1,
  //     NULL,
  //     1
  // );

  // xTaskCreatePinnedToCore(
  //     uploadTask,
  //     "UploadTask",
  //     4096,
  //     NULL,
  //     1,
  //     NULL,
  //     0
  // );

  Serial.println();
  Serial.println("====================================");
  Serial.println("Voice Assistant Ready");
  Serial.println("Command : start <seconds>");
  Serial.println("Example : start 10");
  Serial.println("====================================");
}

// =====================================================
// MAIN LOOP
// =====================================================

void loop() {

  if (!Serial.available()) {
    delay(10);
    return;
  }

  String cmd = Serial.readStringUntil('\n');
  cmd.trim();

  if (!cmd.startsWith("start")) {

    Serial.println("Unknown Command");
    return;

  }

  int seconds = cmd.substring(5).toInt();

  if (seconds <= 0)
    seconds = 5;

  Serial.println();
  Serial.println("==========================");
  Serial.print("Recording Time : ");
  Serial.print(seconds);
  Serial.println(" seconds");
  Serial.println("==========================");

  startRecording();

  legacyRecordAudio(seconds);

  finishRecording();

  Serial.println("Generating Response...");

  

  playWavFromURL();

  Serial.println();
  Serial.println("Ready for next command.");
}