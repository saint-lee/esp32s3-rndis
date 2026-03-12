# ESP32-S3 RNDIS Wi-Fi 브리지

이 프로젝트는 TinyUSB 라이브러리와 RNDIS(Remote NDIS) 프로토콜을 사용하여 ESP32-S3를 USB Wi-Fi 어댑터로 변환합니다.

## 🛠 주요 기능
- **플러그 앤 플레이 (Windows)**: Windows에서 기본적으로 지원하는 RNDIS를 사용합니다.
- **고성능**: 대기 시간과 CPU 사용량을 최소화하기 위해 L2 투명 브리징(Wi-Fi 내부 RX/TX)을 사용합니다.
- **쉬운 설정**: `menuconfig` 또는 `sdkconfig.defaults`를 통해 Wi-Fi 설정을 할 수 있습니다.

## 📂 요구 사항
- **하드웨어**: USB-OTG 포트가 있는 ESP32-S3 DevKit.
- **소프트웨어**: ESP-IDF v5.0+

## 🚀 사용 방법

1.  **Wi-Fi 설정하기**:
    `sdkconfig.defaults`를 수정하거나 `idf.py menuconfig`를 실행하여 `ESP_WIFI_SSID` 및 `ESP_WIFI_PASSWORD`를 설정하세요.

2.  **빌드 및 업로드(Flash)**:
    ```bash
    idf.py set-target esp32s3
    idf.py build
    idf.py flash monitor
    ```

3.  **장치 연결하기**:
    ESP32-S3를 **USB-OTG** 포트(UART/USB-Serial 포트가 아님)를 사용하여 PC에 연결하세요.

4.  **확인하기**:
    - **Windows**: "네트워크 연결"에서 새로운 "Remote NDIS Based Internet Sharing Device"를 확인하세요.
    - **Linux/Mac**: `ifconfig` 또는 `ip a`를 사용하여 새로운 `usb0` 또는 유사한 네트워크 인터페이스를 확인하세요.

## 📝 문제 해결
- **IP 주소가 없는 경우**: ESP32-S3가 DHCP 서버가 있는 Wi-Fi AP(공유기)에 연결되었는지 확인하세요.
- **장치가 인식되지 않는 경우**: ESP32-S3의 올바른 USB 포트에 연결되어 있는지, 그리고 데이터 통신용 케이블을 사용하고 있는지 확인하세요.
