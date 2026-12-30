#!/usr/bin/env bash
set -eu
arduino-cli core update-index
arduino-cli core install esp32:esp32@3.0.7
arduino-cli lib install "lvgl@8.3.11" "ESP32_Display_Panel@1.0.3"
arduino-cli compile --jobs 3 --fqbn esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=huge_app --build-property build.partitions=huge_app --build-property upload.maximum_size=6291456 --build-property 'build.extra_flags=-DLV_CONF_SKIP -DLV_COLOR_DEPTH=16 -DLV_COLOR_16_SWAP=0' --output-dir out firmware/QuarterTurn
cmp firmware/QuarterTurn/partitions.csv out/partitions.csv || python3 -c "import struct; b=open('out/QuarterTurn.ino.partitions.bin','rb').read(); assert all(struct.pack('<II',x,0x600000) in b for x in [0x10000,0x610000])"
