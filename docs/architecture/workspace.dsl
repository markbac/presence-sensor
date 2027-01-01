workspace "Presence sensor" "The C4 model of the modular mmWave presence sensor: one board, one firmware, two enclosures." {

    !identifiers hierarchical

    model {
        resident = person "Resident" "Walks in, sits down, sleeps. Never needs to touch the sensor."
        builder = person "Builder" "Assembles, flashes, tunes and pairs each unit."

        ha = softwareSystem "Home Assistant" "Matter controller. Holds the automations that switch the lights." "External"
        thread = softwareSystem "Thread border routers" "Join the Thread mesh to the home network." "External"
        lights = softwareSystem "Lights" "Room lights and a mirror light, already in Home Assistant." "External"

        sensor = softwareSystem "Presence sensor" "Reports room presence, closeness, temperature, humidity and light level over Matter." {
            firmware = container "Sensor firmware" "Reads the modules, decides presence and publishes it." "C++17, Arduino-ESP32 3.3.12" {
                radarLink = component "Radar link" "Owns both radar serial ports. Turns bytes into readings and sends settings to the LD2412, or to an LD2420 on a breadboard." "UART"
                climate = component "Climate and light" "Reads the SHT41 and BH1750 and corrects for the heat of the case." "I2C"
                modules = component "Module list" "Finds the fitted modules, remembers them, and reports faults." "C++"
                presence = component "Presence logic" "Turns readings into room and close occupancy. No hardware calls, tested on the PC." "C++"
                settings = component "Settings" "Every setting, its limits and its default. Validates before saving." "C++"
                matter = component "Matter node" "Creates the Matter endpoints in a fixed order and publishes changes." "Arduino Matter library"
                console = component "Commands" "Status, settings, learning and pairing, over USB or from the web server. Answers in JSON." "C++, USB serial"
                web = component "Web server" "Wi-Fi mode only: the page, the API, and the home or own Wi-Fi." "ESP-IDF HTTP server"
                app = component "App" "Start-up order, the main loop and the mode button." "C++"
            }
            nvs = container "Settings store" "Settings, the saved module list, the Wi-Fi details and the Matter pairing." "NVS partition in flash" "Store"
            ld2412 = container "LD2412 radar" "Room presence and distance, moving or still." "24 GHz radar module" "Hardware"
            ld2450 = container "LD2450 radar" "Position of up to three people. Optional." "24 GHz radar module" "Optional"
            sht41 = container "SHT41" "Temperature and humidity." "I2C 0x44" "Hardware"
            bh1750 = container "BH1750" "Light level. Large case only." "I2C 0x23" "Optional"
            spare = container "Spare I2C module" "SCD41 CO2 or VL53L1X laser distance. Optional." "I2C 0x29 or 0x62" "Optional"
        }

        resident -> sensor.ld2412 "Is detected by" "24 GHz"
        resident -> sensor.ld2450 "Is located by" "24 GHz"
        builder -> sensor.firmware.console "Tunes and checks" "USB serial, 115200"
        builder -> sensor.firmware.web "Tunes and checks" "HTTP, Wi-Fi mode"
        ha -> sensor.firmware.web "Reads, in Wi-Fi mode" "HTTP API"
        builder -> ha "Pairs the sensor in" "Home Assistant app"

        sensor.ld2412 -> sensor.firmware.radarLink "Sends readings to" "UART 115200 and OUT pin"
        sensor.ld2450 -> sensor.firmware.radarLink "Sends positions to" "UART 256000"
        sensor.firmware.radarLink -> sensor.ld2412 "Configures" "UART 115200"
        sensor.firmware.climate -> sensor.sht41 "Reads" "I2C"
        sensor.firmware.climate -> sensor.bh1750 "Reads" "I2C"
        sensor.firmware.modules -> sensor.spare "Looks for" "I2C"

        sensor.firmware.app -> sensor.firmware.modules "Checks what is fitted with"
        sensor.firmware.app -> sensor.firmware.presence "Feeds readings to"
        sensor.firmware.app -> sensor.firmware.matter "Publishes through"
        sensor.firmware.app -> sensor.firmware.radarLink "Polls"
        sensor.firmware.app -> sensor.firmware.climate "Polls"
        sensor.firmware.console -> sensor.firmware.settings "Reads and changes"
        sensor.firmware.console -> sensor.firmware.modules "Rescans with"
        sensor.firmware.console -> sensor.firmware.presence "Learns the close distance with"
        sensor.firmware.console -> sensor.firmware.matter "Shows and clears pairing with"
        sensor.firmware.web -> sensor.firmware.console "Runs commands with"
        sensor.firmware.app -> sensor.firmware.web "Starts, in Wi-Fi mode"
        sensor.firmware.presence -> sensor.firmware.settings "Reads times and distances from"
        sensor.firmware.radarLink -> sensor.firmware.settings "Reads range and sensitivity from"
        sensor.firmware.settings -> sensor.nvs "Saves to" "NVS"
        sensor.firmware.modules -> sensor.nvs "Remembers modules in" "NVS"
        sensor.firmware.matter -> sensor.nvs "Keeps the pairing in" "NVS"

        sensor.firmware.matter -> thread "Reports through" "Matter over Thread"
        thread -> ha "Forwards to" "IPv6"
        ha -> lights "Switches" "Existing integrations"

        home = deploymentEnvironment "Home" {
            tableGroup = deploymentGroup "Table"
            officeGroup = deploymentGroup "Office"
            deploymentNode "Dressing table unit" "Large case, facing the seat." "PCB, USB-C 5 V" {
                deploymentNode "XIAO ESP32-C6 (dressing table)" "RISC-V, 802.15.4, 4 MB flash." "Module" {
                    containerInstance sensor.firmware tableGroup
                    containerInstance sensor.nvs tableGroup
                }
                containerInstance sensor.ld2412 tableGroup
                containerInstance sensor.sht41 tableGroup
                containerInstance sensor.bh1750 tableGroup
            }
            deploymentNode "Office unit" "Small or large case, table or wall." "PCB, USB-C 5 V" {
                deploymentNode "XIAO ESP32-C6 (office)" "RISC-V, 802.15.4, 4 MB flash." "Module" {
                    containerInstance sensor.firmware officeGroup
                    containerInstance sensor.nvs officeGroup
                }
                containerInstance sensor.ld2412 officeGroup
                containerInstance sensor.sht41 officeGroup
            }
            deploymentNode "Home network" "Thread mesh and LAN." "Thread, Wi-Fi, Ethernet" {
                softwareSystemInstance thread tableGroup,officeGroup
                softwareSystemInstance ha tableGroup,officeGroup
            }
        }
    }

    views {
        systemContext sensor "SystemContext" "The sensor, the people around it and the systems it works with." {
            include *
            include ha lights
            autoLayout lr
        }
        container sensor "Containers" "The firmware, its store and the plug-in modules." {
            include *
            autoLayout lr
        }
        component sensor.firmware "Components" "The parts of the firmware." {
            include *
            autoLayout tb
        }
        dynamic sensor.firmware "Startup" "From power-on to the first report." {
            sensor.firmware.app -> sensor.firmware.modules "Loads the saved list and probes each module"
            sensor.firmware.modules -> sensor.nvs "Reads the saved list"
            sensor.firmware.radarLink -> sensor.ld2412 "Sends range, step and sensitivity"
            sensor.firmware.app -> sensor.firmware.matter "Creates endpoints in the fixed order"
            sensor.firmware.matter -> thread "Joins, or waits to be paired"
            autoLayout lr
        }
        dynamic sensor "MirrorSit" "Someone sits down at the mirror." {
            resident -> sensor.ld2412 "Sits within the close distance"
            sensor.ld2412 -> sensor.firmware "Reports the distance, about 10 times a second"
            sensor.firmware -> thread "Close occupancy on, after 3 s"
            thread -> ha "Forwards"
            ha -> lights "Turns the mirror light on"
            autoLayout lr
        }
        deployment * home "Deployment" "Two example units." {
            include *
            autoLayout lr
        }
        styles {
            element "Person" {
                shape person
                background #0b4f8a
                color #ffffff
            }
            element "Software System" {
                background #1168bd
                color #ffffff
            }
            element "External" {
                background #8a8a8a
                color #ffffff
            }
            element "Container" {
                background #438dd5
                color #ffffff
            }
            element "Component" {
                background #85bbf0
                color #000000
            }
            element "Store" {
                shape cylinder
            }
            element "Hardware" {
                background #2e7d5b
                color #ffffff
            }
            element "Optional" {
                background #dcefe6
                color #000000
                border dashed
            }
        }
    }
}
