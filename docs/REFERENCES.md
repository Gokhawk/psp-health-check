# Where the reference values come from

| Value | Source |
|---|---|
| Battery PSP-1000 1800 mAh, PSP-2000/3000 1200 mAh | capacities of the original batteries, see [PSP model differences](https://consolemods.org/wiki/PSP:PSP_Model_Differences) and [ufinebattery.com](https://www.ufinebattery.com/blog/psp-1000-2000-3000-battery/) |
| Battery PSP Go 930 mAh | 3.7 V, 930 mAh in the [iFixit guides](https://www.ifixit.com/Parts/Sony_Game_Console/Batteries) |
| Battery PSP Street 900 mAh | the usual replacement battery ([iFixit](https://www.ifixit.com/products/sony-psp-e1000-replacement-battery)); no official figure was found |
| Memory card, about 16 MB/s read and 15 MB/s write | the best results of a community test of microSD cards and adapters in a PSP-3000 (r/PSP, July 2023, "PSP 3000 Memory cards & adapters test"). Other models may differ |
| UMD, at most 1.37 MB/s | the format's rate of 11 Mbit/s ([UMD](https://psdevwiki.com/psp/UMD)) |
| Built-in microphone | came with the PSP-3000 ([TechCrunch](https://techcrunch.com/2008/07/22/is-this-the-psp-3000/amp/)) |
| Stick, damaged from 50 off centre | the guide of [Analogic PadCheker](https://www.gamebrew.org/wiki/Analogic_PadCheker_PSP) |
| Screen, faint horizontal lines are normal on a PSP-3000 | Sony in October 2008: a property of the new screen ([Engadget](https://www.engadget.com/2008/10/21/psp-3000-scanlines-a-hardware-feature-no-fix-planned/)) |
| Model names | [SKU models](https://playstationdev.wiki/pspdevwiki/index.php/SKU_Models), column "Generation" |

Sources of the "good to know" pages:

| Statement | Source |
|---|---|
| The gauge drifts with partial charges; run down to "low battery" and charge fully, about every 3 months | [Battery University BU-603](https://batteryuniversity.com/article/bu-603-how-to-calibrate-a-smart-battery). That running empty and a full charge with the PSP off can set the gauge right was seen on one PSP-3000 |
| The charge level shown may not be exact; the power light flashes green when the battery is low, the orange light goes out when it is full; charge at 10 to 30 °C | Sony, [PSP-E1000 manual](https://www.playstation.com/content/dam/global_pdc/en/corporate/support/manuals/psp-docs/ENEU_PSP%20E-1000_Web.pdf), pages 12 to 14 |
| A device should be off while it charges, its own use confuses the charger | [Battery University BU-409](https://batteryuniversity.com/article/bu-409-charging-lithium-ion). That a PSP can also end the charge early was seen on one PSP-3000 |
| Heat and a full charge wear a battery; store it at about 40 % (after a year at 25 °C: 96 % of the capacity left, stored full 80 %) | [Battery University BU-702](https://batteryuniversity.com/article/bu-702-how-to-store-batteries), [BU-808](https://batteryuniversity.com/article/bu-808-how-to-prolong-lithium-based-batteries) |
| Store it cool and dry, outside the PSP; replace a bulging one at once; do not open it or press on it | Sony, [PSP-3001 safety booklet](https://manualsonline.com/manuals/mfg/sony/psp3001.html?p=11) |
| Counterfeit cards work until their real size is full; stop writing to a card that lost data | [Rossmann Group](https://rossmanngroup.com/counterfeit-sd-cards), [F3](https://sources.debian.org/src/f3/9.0-1/doc/usage.rst) |
| Turn the stick in circles on the System Information screen; never pull it out from the front | Sony, PSP-E1000 manual (above), "Before using the analog stick" |
| Cleaning the rubber connector of the stick helped some owners, not all | [iFixit answers](https://ts.ifixit.com/Answers/View/34045/PSP+Analog+seems+stuck,+always+running+right) |
| A few dark or always lit pixels are normal; the screen is glass; no direct sun, no solvents | Sony, PSP-E1000 manual, "LCD screen" |
| Dead and stuck pixels; a stuck one sometimes recovers | [Engadget](https://engadget.com/2252808/dead-pixel-vs-stuck-difference-between), [Corsair](https://www.corsair.com/explorer/glossary/what-is-a-dead-pixel/) |
| Do not touch the lens; wipe discs with a soft cloth without chemicals; moisture after coming in from the cold | Sony, PSP-E1000 manual, "About the pickup", "Universal Media Disc handling", "Moisture condensation" |
| Custom firmware can switch the UMD drive off | [ARK-4 release notes](https://newreleases.io/project/github/PSP-Archive/ARK-4/release/r42065) |
| 802.11b only | Sony, [PSP-3000 manual (Japanese)](https://www.jp.playstation.com/content/dam/global_pdc/en/corporate/support/manuals/psp-docs/JA_PSP-3000MHB_WEB.pdf), specifications |
| WPA but not WPA2 | [D-Link](https://dlink.com/be/fr/support/faq/access-points-and-range-extenders/why-will-my-psp-playstation-portable-not-connect-to-my-router-when-i-am-using-wpa-auto); a mixed mode is a [user's advice](https://community.netgear.com/t5/Nighthawk-WiFi-Routers/Can-t-connect-my-PSP-to-the-router/m-p/1553353) |
| A headset replaces the built-in microphone; headphones silence the speakers; sound button, AVLS | Sony, PSP-3000 manual (Japanese), page 19 |
| Dirty headphone socket | [iFixit, PSP-1000 troubleshooting](https://www.ifixit.com/Wiki/PSP_1000_Troubleshooting) |

What these pages say about worn buttons, crackling speakers and loose cables is general repair experience without a source of its own, and is worded as likely, not certain.

These limits are this program's own choice, not a standard: battery "good" from 80 % and "badly worn" below 60 %, stick "good" up to 20,
card "slow" below 5 MB/s, battery shown in red from 45 °C, "charge incomplete?" when the voltage stays 60 mV below the usual one (3.84 V at 80 %, 3.92 V at 90 %, 4.01 V at 100 %, measured on one PSP-3000 with a used battery) five minutes after the charger was pulled, game load stopped at 3.50 V and the full capacity test at 3.55 V (about 10 and 25 minutes before the end in a complete run of the same battery), "does not charge" after 3 minutes with the charger below 90 %.
