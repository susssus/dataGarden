# Shopping carts

If you already have a Raspberry Pi, **skip the Adafruit Feather for phase 1.** Buy the DigiKey 555 kit + TENS pads + a breadboard/jumpers if you do not have them. A cheap USB-MIDI interface (~10 €) is the easiest way off the Pi into Ableton or a synth.

You cannot check out Adafruit + DigiKey in one click.

## 1. Adafruit (only if you still want a battery BLE box later)

Add these (all in stock when last checked):

1. [Feather ESP32-S3 8MB — $17.50](https://www.adafruit.com/product/5323)
2. [LiPo 2000mAh — $12.50](https://www.adafruit.com/product/2011) (or cheaper [400mAh Feather pack](https://www.adafruit.com/product/4237))
3. [Half-size breadboard — $4.95](https://www.adafruit.com/product/64)
4. [Male/male jumpers 6" — ~$2](https://www.adafruit.com/product/758)
5. [USB-C cable — ~$3](https://www.adafruit.com/product/4474)
6. [Resistor pack — ~$8](https://www.adafruit.com/product/2143)
7. [3.5 mm TRS jack — ~$1](https://www.adafruit.com/product/1430)
8. Optional: [stacking headers](https://www.adafruit.com/product/2886)

Adafruit has no public multi-add URL. Open each link → Add to Cart. Ships internationally (Finland: duties possible).

## 2. DigiKey FastAdd (555 + MIDI passives)

Click this; it pre-fills FastAdd. Press **Submit**, then add to cart. Skip lines that error (part numbers move):

https://www.digikey.com/classic/ordering/fastadd.aspx?newcart=true&part1=TLC555CP-ND&qty1=2&cref1=CMOS-555&part2=A100204-ND&qty2=2&cref2=DIP8-socket&part3=CP-3525NG-ND&qty3=2&cref3=TRS-TypeA&part4=CF14JT220RCT-ND&qty4=20&cref4=R220&part5=CF14JT100KCT-ND&qty5=20&cref5=R100k&part6=PTV09A-4020F-B103-ND&qty6=1&cref6=POT10k

If `TLC555CP-ND` fails, search **TLC555CP** (Texas Instruments, PDIP-8, CMOS, 2–15 V). Do **not** buy LM555/NE555 bipolar.

DigiKey ships to Finland (their site quoted ~48 h). Free delivery over $60 USD.

TI direct if DigiKey is weird: [TLC555CP](https://www.ti.com/product/TLC555/part-details/TLC555CP)

## 3. Pi extras (optional)

- Class-compliant USB MIDI cable/interface — skip soldering UART MIDI
- Breadboard + jumpers if the junk drawer is empty ([Adafruit 64](https://www.adafruit.com/product/64) + [758](https://www.adafruit.com/product/758))
- Power the Pi from a USB power bank while measuring if wall-wart noise shows up in the MIDI

## 4. Electrodes (Amazon or pharmacy)

- Leads: [TENS electrode lead with snaps](https://www.amazon.com/Electrode-Digital-Device-Tens-Machine/dp/B00P67RMGC)
- Pads: search “TENS electrode pads snap 2 inch” — reusable gel, not mushroom clips

## Do not buy

PlantWave, Pocket SCÍON, Biotron, or the discontinued [Tindie Biodata kit](https://www.tindie.com/products/e4progress/biodata-sonification-kit/) (sold out since 2023).
