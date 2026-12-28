# Fix a problem

Start with the settings page. It names any fault in plain words. Over USB, the command `status` shows the same.

## Lights

| What you see | Try this |
|---|---|
| Lights go off while someone sits still | Lower **Still threshold**. Make **Room empty after** longer. Check that nothing stands in front of the unit |
| Lights stay on in an empty room | Look at the distance on the live strip. If it is a fan or a curtain, [ignore that distance](../setup/tune.md#a-fan-or-a-curtain) |
| Lights come on when someone passes outside | Make **Furthest distance** shorter |
| The mirror light comes on when someone walks past | Make **Close turns on after** longer, or choose **Measure my seat** again |
| Lights react late | In Wi-Fi mode this is normal, because Home Assistant asks every few seconds. Use Thread for lights |

## Connection

| What you see | Try this |
|---|---|
| **Connect** is missing on the settings page | Use Chrome or Edge on a computer. Other browsers and phones cannot use USB devices |
| The unit is not in the list | Try another cable. Some only charge. Close any other program that uses the port |
| It will not pair | Check that the border router is on and the phone's Bluetooth is on. Hold the button for 10 seconds and start again |
| The wrong unit paired | Only one new unit may be powered at a time, because they share a code |
| A sensor is missing after you added a module | Choose **Find modules**, restart, then remove and pair the unit again |
| `presence-ab0c.local` does not open | Use the unit's own name. If that fails, use the number shown as `ip` in `status` |
| You have lost the page password | Connect over USB and choose **Show the page password** |

## Readings

| What you see | Try this |
|---|---|
| Temperature is too high | [Correct the heat](../setup/tune.md#temperature) after 2 hours of running |
| A value never changes | A module may have come loose. The unit keeps the last value and shows a fault |
| Light level never goes below 1 lux in Home Assistant | This is normal. 1 lux is the lowest that can be sent over Matter |

## Faults

| Fault | Means |
|---|---|
| `ld2412`, `sht41`, `bh1750`, `scd41` | That module does not answer. Unplug the power and check its plug |
| `radar_setup` | The radar did not accept its settings. The unit keeps trying |
| `heat` | More than 3 °C has to come off the temperature. Clear the slots |
| `hot` | The processor is above 85 °C. Unplug the unit and find out why |
| `storage` | The page password could not be saved, so it changes at the next start |

## Still stuck?

[Open an issue](https://github.com/markbac/presence-sensor/issues). Include the `fw` version and the faults from `status`. **Leave out** passwords, Wi-Fi names and pairing codes: the repository is public.
