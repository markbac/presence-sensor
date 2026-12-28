# Connect with Wi-Fi

In Wi-Fi mode the unit has its own web page and an API. Matter is off.

## Change to Wi-Fi mode

1. Find the page password. Connect over USB, open the [settings page](../settings/index.html), and choose **Show the page password**. Write it on the unit's label.
2. Hold the button for 3 to 10 seconds, until its light blinks, and let go. The unit restarts.

## Join it to your home

1. On your phone, join the Wi-Fi named after the unit, such as `presence-ab0c`. Its password is the page password.
2. Open `http://192.168.4.1`. Enter any user name, and the page password.
3. Under **Name and network**, enter the name and password of your home Wi-Fi. Save, and restart the unit.
4. Go back to your home Wi-Fi and open the unit's own address, such as `http://presence-ab0c.local`.

You can stop after step 2. The unit then works on its own, with no home network.

```mermaid title="Which network it uses"
stateDiagram-v2
  state "On your home Wi-Fi" as Home
  state "Makes its own Wi-Fi" as Own
  [*] --> Own: no home Wi-Fi saved
  [*] --> Home: home Wi-Fi saved
  Home --> Own: lost for a minute
  Own --> Home: found again
```

## Keep it private

- The page and API use plain HTTP. Anyone on the same network could read the traffic, so do not open them to the internet.
- The unit never shows your home Wi-Fi password, not even over USB.
- Holding the button for 10 seconds forgets the home Wi-Fi and makes a new page password.

## Use the API

```bash
curl -u admin http://presence-ab0c.local/api/status
```

Every request is described under [Web page and API](../reference/web-api.md), with a ready example for Home Assistant.
