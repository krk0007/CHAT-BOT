from flask import Flask, send_file, request
from gtts import gTTS
import subprocess
import requests
import wave
from faster_whisper import WhisperModel

model = WhisperModel("tiny")

app = Flask(__name__)

TEXT_FILE = "text.txt"
wav = None

@app.route("/speak")
def speak():

    user_text = request.args.get("text", "")

    print("Question:", user_text)

    response = requests.post(
        "http://127.0.0.1:11434/api/generate",
        json={
            "model": "llama3.2",
            "prompt": f"""
You are a voice assistant.

Rules:
- Answer in one sentence.
- Maximum 30 words.
- No bullet points.
- Be concise.

Question:
{user_text}
""",
            "stream": False,
            "options": {
                "num_predict": 50
            }
        }
    )

    answer = response.json()["response"]

    print("Answer:", answer)

    with open(TEXT_FILE, "w", encoding="utf-8") as f:
        f.write(answer)

    return "OK"


@app.route("/upload_audio", methods=["POST"])
def upload_audio():

    pcm = request.data

    with wave.open("voice.wav", "wb") as wav:
        wav.setnchannels(1)
        wav.setsampwidth(2)
        wav.setframerate(16000)
        wav.writeframes(pcm)

    print("voice.wav saved")

    segments, info = model.transcribe("voice.wav")

    user_text = ""

    for segment in segments:
        user_text += segment.text + " "

    user_text = user_text.strip()

    print("Recognized:", user_text)

    response = requests.post(
        "http://127.0.0.1:11434/api/generate",
        json={
            "model": "llama3.2",
            "prompt": f"""
You are a voice assistant.

Rules:
- Answer in one sentence.
- Maximum 30 words.
- No bullet points.
- Be concise.

Question:
{user_text}
""",
            "stream": False,
            "options": {
                "num_predict": 50
            }
        }
    )

    answer = response.json()["response"]

    print("Answer:", answer)

    with open(TEXT_FILE, "w", encoding="utf-8") as f:
        f.write(answer)

    return "OK"
@app.route("/start_recording", methods=["POST"])
def start_recording():

    global wav

    wav = wave.open("voice.wav", "wb")
    wav.setnchannels(1)
    wav.setsampwidth(2)
    wav.setframerate(16000)

    print("Recording Started")

    return "OK"


@app.route("/audio_chunk", methods=["POST"])
def audio_chunk():

    global wav

    if wav is None:
        return "No Recording", 400

    wav.writeframes(request.data)

    return "OK"

@app.route("/finish_recording", methods=["POST"])
def finish_recording():

    global wav

    if wav is None:
        return "No Recording", 400

    wav.close()
    wav = None

    print("Recording Finished")

    segments, info = model.transcribe("voice.wav")

    user_text = ""

    for segment in segments:
        user_text += segment.text + " "

    user_text = user_text.strip()

    print("Recognized:", user_text)

    response = requests.post(
        "http://127.0.0.1:11434/api/generate",
        json={
            "model": "llama3.2",
            "prompt": f"""
You are a voice assistant.

Rules:
- Answer in one sentence.
- Maximum 30 words.
- No bullet points.
- Be concise.

Question:
{user_text}
""",
            "stream": False,
            "options": {
                "num_predict": 50
            }
        }
    )

    answer = response.json()["response"]

    print("Answer:", answer)

    with open(TEXT_FILE, "w", encoding="utf-8") as f:
        f.write(answer)

    return "OK"

@app.route("/voice")
def voice():

    segments, info = model.transcribe("voice.wav")

    user_text = ""

    for segment in segments:
        user_text += segment.text + " "

    print("Question:", user_text)

    response = requests.post(
        "http://127.0.0.1:11434/api/generate",
        json={
            "model": "llama3.2",
            "prompt": f"""
You are a voice assistant.

Rules:
- Answer in one sentence.
- Maximum 30 words.
- No bullet points.
- Be concise.

Question:
{user_text}
""",
            "stream": False,
            "options": {
                "num_predict": 50
            }
        }
    )

    answer = response.json()["response"]

    print("Answer:", answer)

    with open(TEXT_FILE, "w", encoding="utf-8") as f:
        f.write(answer)

    return "OK"


@app.route("/audio.wav")
def audio():

    with open(TEXT_FILE, "r", encoding="utf-8") as f:
        text = f.read().strip()

    if not text:
        text = "Hello"

    tts = gTTS(text=text, lang="en")
    tts.save("temp.mp3")

    subprocess.run([
        "ffmpeg",
        "-y",
        "-i", "temp.mp3",
        "-ar", "24000",
        "-ac", "1",
        "-sample_fmt", "s16",
        "audio.wav"
    ])

    return send_file("audio.wav", mimetype="audio/wav")


if __name__ == "__main__":
    app.run(host="0.0.0.0", port=8000)
