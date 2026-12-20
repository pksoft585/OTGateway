#pragma once

#include <Arduino.h>

static const char OTA_PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>OTG Display Update</title>

<style>
* {
    box-sizing: border-box;
}

body {
    font-family: Arial, sans-serif;
    background: #f2f2f2;
    margin: 0;
    padding: 20px;
}

.container {
    max-width: 420px;
    margin: 30px auto;
    padding: 25px;
    background: white;
    border-radius: 12px;
    box-shadow: 0 2px 10px #0002;
}

.header {
    display: flex;
    justify-content: space-between;
    align-items: center;
    gap: 12px;
}

h2 {
    margin: 0;
    font-size: 22px;
}

select {
    padding: 7px;
    border: 1px solid #ccc;
    border-radius: 6px;
    background: white;
}

.version {
    text-align: center;
    color: #666;
    margin: 25px 0;
}

.file-picker {
    display: block;
    width: 100%;
    padding: 12px;
    margin: 15px 0 8px;
    border: 1px solid #ccc;
    border-radius: 6px;
    text-align: center;
    cursor: pointer;
}

#firmware {
    display: none;
}

#fileName {
    display: block;
    min-height: 20px;
    margin-bottom: 15px;
    color: #666;
    font-size: 13px;
    overflow-wrap: anywhere;
}

button {
    width: 100%;
    padding: 13px;
    margin-top: 10px;
    border: 0;
    border-radius: 6px;
    color: white;
    background: #1565c0;
    font-size: 16px;
    cursor: pointer;
}

button:disabled {
    opacity: 0.6;
    cursor: wait;
}

#status {
    text-align: center;
    margin-top: 15px;
    font-weight: bold;
    overflow-wrap: anywhere;
}
</style>
</head>

<body>
<div class="container">

    <div class="header">
        <h2 data-i18n="title">OTGateway Update</h2>

        <select id="language" aria-label="Language">
            <option value="EN">EN</option>
            <option value="CN">中文</option>
            <option value="IT">IT</option>
            <option value="NL">NL</option>
            <option value="RU">RU</option>
            <option value="CZ">CZ</option>
            <option value="SK">SK</option>
        </select>
    </div>

    <div class="version">
        <span data-i18n="firmware">Firmware</span>:
        <strong>__BUILD_VERSION__</strong>
    </div>

    <form id="uploadForm">
        <div id="fileControls">
            <label class="file-picker" for="firmware" data-i18n="chooseFile">
                Choose firmware file
            </label>

            <input type="file" id="firmware" accept=".bin" required>
            <span id="fileName"></span>
        </div>

        <button type="submit" id="updateButton" data-i18n="update">
            Update
        </button>
    </form>
    
    <button id="exitButton" type="button" data-i18n="exit">
        Exit
    </button>

    <div id="status"></div>
</div>

<script>
const translations = {
EN: {
        title: "OTG Display Update",
        firmware: "Firmware",
        chooseFile: "Choose firmware file",
        update: "Update",
        updating: "Updating...",
        exit: "Exit",
        noFile: "Select a firmware .bin file",
        success: "Update successful. Restarting...",
        failed: "Update failed",
        ok: "OK",
        error: "Error"
    },
    CN: {
        title: "OTG Display 更新",
        firmware: "固件版本",
        chooseFile: "选择固件文件",
        update: "更新",
        updating: "正在更新...",
        exit: "退出",
        noFile: "请选择 .bin 固件文件",
        success: "更新成功，正在重启...",
        failed: "更新失败",
        ok: "成功",
        error: "错误"
    },
    IT: {
        title: "Aggiornamento OTG Display",
        firmware: "Firmware",
        chooseFile: "Scegli file firmware",
        update: "Aggiorna",
        updating: "Aggiornamento...",
        exit: "Esci",
        noFile: "Seleziona un file firmware .bin",
        success: "Aggiornamento riuscito. Riavvio...",
        failed: "Aggiornamento non riuscito",
        ok: "OK",
        error: "Errore"
    },
    NL: {
        title: "OTG Display Update",
        firmware: "Firmware",
        chooseFile: "Kies firmwarebestand",
        update: "Bijwerken",
        updating: "Bijwerken...",
        exit: "Afsluiten",
        noFile: "Selecteer een .bin firmwarebestand",
        success: "Update geslaagd. Opnieuw opstarten...",
        failed: "Update mislukt",
        ok: "OK",
        error: "Fout"
    },
    RU: {
        title: "OTG Display Update",
        firmware: "Прошивка",
        chooseFile: "Выбрать файл прошивки",
        update: "Обновить",
        updating: "Обновление...",
        exit: "Выход",
        noFile: "Выберите файл прошивки .bin",
        success: "Обновление успешно. Перезагрузка...",
        failed: "Ошибка обновления",
        ok: "OK",
        error: "Ошибка"
    },
    CZ: {
        title: "Aktualizace OTG Display",
        firmware: "Firmware",
        chooseFile: "Vybrat soubor firmware",
        update: "Aktualizovat",
        updating: "Aktualizuji...",
        exit: "Konec",
        noFile: "Vyberte soubor firmware .bin",
        success: "Aktualizace úspěšná. Restartování...",
        failed: "Aktualizace selhala",
        ok: "OK",
        error: "Chyba"
    },
    SK: {
        title: "Aktualizácia OTG Display",
        firmware: "Firmware",
        chooseFile: "Vybrať súbor firmware",
        update: "Aktualizovať",
        updating: "Aktualizujem...",
        exit: "Koniec",
        noFile: "Vyberte súbor firmware .bin",
        success: "Aktualizácia úspešná. Reštartovanie...",
        failed: "Aktualizácia zlyhala",
        ok: "OK",
        error: "Chyba"
    }
};

const languageSelect = document.getElementById("language");
const form = document.getElementById("uploadForm");
const firmwareInput = document.getElementById("firmware");
const fileName = document.getElementById("fileName");
const updateButton = document.getElementById("updateButton");
const exitButton = document.getElementById("exitButton");
const statusText = document.getElementById("status");
const fileControls = document.getElementById("fileControls");

function isCaptivePortal() {
    const ua = navigator.userAgent || "";
    const isIOSCaptive = /CaptiveNetworkSupport/i.test(ua);
    const isAndroidWebView = /\bwv\b/i.test(ua) || (/Android/i.test(ua) && /Version\/\d+\.\d+/i.test(ua));
    return isIOSCaptive || isAndroidWebView;
}

const captiveMode = isCaptivePortal();

if (captiveMode) {
    fileName.style.display = "none";
    fileControls.style.display = "none";
    firmwareInput.required = false;
}

function detectLanguage() {
    const browserLanguage =
        (navigator.language || navigator.userLanguage || "en").toLowerCase();

    if (browserLanguage.startsWith("zh")) return "CN";

    const code = browserLanguage.split("-")[0].toUpperCase();
    return translations[code] ? code : "EN";
}

function setLanguage(language) {
    if (!translations[language]) language = "EN";

    languageSelect.value = language;
    document.documentElement.lang = language.toLowerCase();

    document.title = translations[language].title;

    document.querySelectorAll("[data-i18n]").forEach(element => {
        const key = element.dataset.i18n;
        element.textContent = translations[language][key];
    });
}

function currentLanguage() {
    return translations[languageSelect.value] || translations.EN;
}

let savedLanguage = null;

try {
    savedLanguage = localStorage.getItem("otg_ota_lang");
} catch (e) {
    // localStorage may be unavailable
}

setLanguage(
    savedLanguage && translations[savedLanguage]
        ? savedLanguage
        : detectLanguage()
);

languageSelect.addEventListener("change", () => {
    const language = languageSelect.value;

    try {
        localStorage.setItem("otg_ota_lang", language);
    } catch (e) {
        // Continue without persistence
    }

    setLanguage(language);
});

firmwareInput.addEventListener("change", () => {
    fileName.textContent = firmwareInput.files.length
        ? firmwareInput.files[0].name
        : "";
});

exitButton.addEventListener("click", () => {
    location.href = "/exit";
});

form.addEventListener("submit", async event => {
    event.preventDefault();

    if (captiveMode) {
        window.location.href =
            "intent://192.168.4.1/#Intent;" +
            "scheme=http;" +
            "action=android.intent.action.VIEW;" +
            "category=android.intent.category.BROWSABLE;" +
            "end";
        return;
    }

    const t = currentLanguage();
    const file = firmwareInput.files[0];

    if (!file || !file.name.toLowerCase().endsWith(".bin")) {
        statusText.textContent = t.noFile;
        statusText.style.color = "red";
        return;
    }

    updateButton.disabled = true;
    updateButton.textContent = t.updating;
    updateButton.style.background = "#1565c0";
    statusText.textContent = "";

    const data = new FormData();
    data.append("fw_size", file.size);
    data.append("fw", file, file.name);

    try {
        const response = await fetch("/update", {
            method: "POST",
            body: data
        });

        if (!response.ok) {
            throw new Error(t.failed);
        }

        updateButton.textContent = t.ok;
        updateButton.style.background = "green";
        statusText.textContent = t.success;
        statusText.style.color = "green";

    } catch (error) {
        updateButton.disabled = false;
        updateButton.textContent = t.error;
        updateButton.style.background = "red";
        statusText.textContent = error.message || t.failed;
        statusText.style.color = "red";
    }
});
</script>
</body>
</html>
)rawliteral";
