## Arduino code for HAB receiver with Lilygo T3S3

The code is based on the examples provided by [Lilygo](https://github.com/Xinyuan-LilyGO) in GitHub.

### What it does

- Receives LoRa on hardcoded values (frequency, SF etc)
- Appends SNR and RSSI to above
- Sends this information over serial port in JSON format

A python script can read this data for further processing, such as sending this to Sondehub. 

### Initial setup  

Follow the instructions on the [transmitter codebase](https://github.com/ZL2ST/HAB-transmit) to setup the board, libraries etc.

Note that it uses the T3S3 board from Lilygo. In case you want to use something else, such as a spare T Beam Supreme, adjust accordingly.

Board setting for T3S3 such as CPU Frequency and Partition Scheme are provided [here](https://wiki.lilygo.cc/get_started/en/LoRa_GPS/T3S3/T3S3.html#Arduino). 

The order of the settings and names slightly vary, but it mostly works.

Go to ```utilities.h``` and make sure that this is uncommented: ```#define T3_S3_V1_2_SX1262```

### License

Copyright (c) 2026 Shaf ZL2ST

This project is licensed under the **MIT License**. For the full license terms and conditions, please see the [LICENSE](LICENSE) file.
