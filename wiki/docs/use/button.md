# The button

There is one button, on the side opposite the USB cable. A small light shows through the wall beside it while you hold it.

| Hold it for | Light | Then |
|---|---|---|
| Less than 3 seconds | Off | Nothing happens |
| 3 to 10 seconds, and let go | Blinks | Changes between Thread and Wi-Fi mode |
| 10 seconds | Steady | Forgets the network, and starts as new on it |

```mermaid title="What a hold does"
flowchart LR
  p["Hold the button"] --> a["3 s<br/>light blinks"] --> b["10 s<br/>light steady"]
  a -.->|"let go"| m["Changes mode<br/>and restarts"]
  b --> r["Clears the network<br/>and restarts"]
```

## What a 10 second hold clears

| In Thread mode | In Wi-Fi mode |
|---|---|
| The Matter pairing | The home Wi-Fi details, and it makes a new page password |

**Your other settings stay**, such as distances, times and the heat correction. To reset those, choose **Restore first settings** on the settings page.

The light is off at all other times, so it does not disturb a bedroom.
