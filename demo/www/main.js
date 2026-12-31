// Demo page: runs the emulated ESP32-C5 and shows the board and the serial console.

import { drawXiao } from "./xiao.js";

const CONSOLE_LINES = 500;

const deviceElement = document.getElementById("device");
const statusElement = document.getElementById("status");
const commandButtons = document.querySelectorAll("[data-command]");
const consoleElement = document.getElementById("console");
const commandForm = document.getElementById("command-form");
const commandInput = document.getElementById("command");

function showError(text) {
  statusElement.textContent = `The demo stopped: ${text}`;
  statusElement.className = "error";
}

function showOutput(text) {
  consoleElement.textContent = (consoleElement.textContent + text).split("\n").slice(-CONSOLE_LINES).join("\n");
  consoleElement.scrollTop = consoleElement.scrollHeight;
}

async function start() {
  drawXiao(deviceElement, false);
  const response = await fetch("firmware.bin");
  if (!response.ok) throw new Error(`cannot load the firmware (HTTP ${response.status})`);
  const firmware = await response.arrayBuffer();

  const worker = new Worker("emulator-worker.js", { type: "module" });
  worker.onmessage = ({ data }) => {
    if (data.error) showError(data.error);
    else if (data.led !== undefined) {
      statusElement.textContent = "Running";
      drawXiao(deviceElement, data.led);
    }
    else showOutput(data.output);
  };
  worker.onerror = (event) => showError(event.message);
  worker.postMessage({ firmware }, [firmware]);

  const send = (command) => worker.postMessage({ input: `${command}\r` });
  commandForm.onsubmit = (event) => {
    event.preventDefault();
    send(commandInput.value);
    commandInput.value = "";
  };
  for (const button of commandButtons) button.onclick = () => send(button.dataset.command);
  statusElement.textContent = "Starting...";
}

start().catch((error) => showError(error.message));
