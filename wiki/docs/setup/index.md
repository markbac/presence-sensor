# Load the firmware

You do this once for each unit, with a USB cable. There is no update over the air, so keep the USB port within reach.

!!! note
    The firmware compiles and passes its tests on a PC. It has not run on a board yet.

## What you need

- A computer with [Git](https://git-scm.com) and [PlatformIO](https://platformio.org/install/cli).
- A USB-C cable that carries data. Some only charge.

## Steps

1. Get the project:

    ```bash
    git clone -b breadboard https://github.com/markbac/presence-sensor
    cd presence-sensor
    ```

2. Plug in the unit.
3. Build and load it. The first build downloads the tools, so it takes a while:

    ```bash
    pio run -t upload
    ```

    For a Waveshare ESP32-C6-DEV-KIT-N8 on a breadboard, use this instead:

    ```bash
    pio run -e waveshare -t upload
    ```

    For a XIAO ESP32-**C5**, use `pio run -e xiao_c5 -t upload`.

4. Open the [settings page](../settings/index.html) in Chrome or Edge and choose **Connect**. The live readings appear. A Waveshare board shows up on the computer as two ports, and the page offers only the right one.

If the upload cannot find the unit, hold **BOOT** on the board while you plug it in, and try again.

## First start

The unit looks for its modules for 2 seconds and saves what it finds.

```mermaid title="The first start"
flowchart LR
  a["Power on"] --> b{"Radar and SHT41<br/>found?"}
  b -->|"Yes"| c["Saves the list<br/>of modules"] --> d["Ready to pair"]
  b -->|"No"| e["Shows a fault and<br/>stays unpaired"]
```

If it shows a fault, fix the wiring and choose **Find modules** on the settings page.

## Next

- [Thread and Matter](matter.md), the usual choice for lights.
- [Wi-Fi](wifi.md), for the web page and the API.
