// Runs the ESP32-C5 emulator, so that the page stays responsive.
//
// Receives { firmware: ArrayBuffer } once, then { input: string } for serial input.
// Posts { output: string } for serial output, { led: boolean } when the user LED changes
// and { error: string } when the emulator stops.

import init, { WasmEmulator } from "./emulator/pkg/esp_emu.js";
import { CosimPump } from "./emulator/cosim.js";

// LED_BUILTIN of the XIAO ESP32-C5, active low
const LED_PIN = 27;

// The firmware never sleeps, so the emulator needs large batches to keep up a fair speed
const BATCH_INSTRUCTIONS = 100000;

let emulator;

const postError = (error) => postMessage({ error: String(error?.message ?? error) });

/** Returns a function that posts the state of the LED when it differs from the last time. */
function ledWatcher() {
  let last;
  return () => {
    const [levels, , outputs] = emulator.gpio_state();
    const isSet = (pins) => Boolean((pins >>> LED_PIN) & 1);
    if (!isSet(outputs)) return; // The firmware has not configured the pin yet
    const led = !isSet(levels);
    if (led === last) return;
    last = led;
    postMessage({ led });
  };
}

async function run(firmware) {
  await init();
  emulator = new WasmEmulator("esp32c5");
  emulator.load_default_rom();
  emulator.set_console("usb-jtag"); // Serial of this board is the USB Serial/JTAG port
  emulator.load_firmware(new Uint8Array(firmware));
  new CosimPump(emulator).start((output) => postMessage({ output }), postError, {
    onBatch: ledWatcher(),
    batchInstructions: BATCH_INSTRUCTIONS,
  });
}

onmessage = ({ data }) => {
  if (data.firmware) run(data.firmware).catch(postError);
  else emulator?.uart_input(new TextEncoder().encode(data.input));
};
