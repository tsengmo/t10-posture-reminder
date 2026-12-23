# T10 彎腰姿勢提醒（照服員彎腰姿勢提醒）

115 智慧雨林人才培育計畫｜STEM 專題（Capstone）。本裝置以 ESP32 搭配 MPU6050 姿態感測器，固定於照服員腰帶後側，即時偵測彎腰角度：開機後先站直 3 秒自動校準站直基準角度，彎腰超過 45° 且持續 5 秒即以震動馬達提醒，提醒次數每 10 秒經 MQTT 上傳，供後續排班與輔具規劃參考。對應痛點：痛點 17——移位、上下床與體重量測的照顧者體力負荷。

> ⚠️ 倫理紅線：本裝置資料只用於排班與輔具規劃，不得作為個人績效考核；使用前須取得照服員同意。

## Wi-Fi 三層配網（免改程式換 Wi-Fi）

韌體內建三層配網，換 Wi-Fi 不用改程式重新燒錄（需安裝 **WiFiManager（tzapu）** 函式庫，見下方函式庫清單）：

1. **記憶上次成功網路**：Preferences 記住上次成功連上的 Wi-Fi，開機先試連 10 秒。
2. **預設清單**：`DEFAULT_WIFI_LIST` 逐組試連（每組 10 秒）。公開版只有 placeholder（`YOUR_WIFI_SSID` / `YOUR_WIFI_PASSWORD`），程式會自動跳過；自己燒錄版可填家裡／常用熱點，但**真密碼切勿推上公開 repo**。
3. **配網熱點**：前兩層都連不上時，裝置開熱點 `T10-Setup`（密碼 `12345678`），手機連上後開 `192.168.4.1` 選網路輸密碼，成功後存入 Preferences。配網頁為繁體中文介面（中文標題＋按鈕／標籤中文化，如「設定 Wi-Fi／裝置資訊／離開／更新韌體」）。熱點開啟期間（最長 180 秒）主迴圈暫停，配網完成或逾時後恢復。

已連網時可用儀表板「Wi-Fi 設定」區塊遠端掃描／切換：儀表板送 `CMD_SCAN_WIFI` 到下行 topic `t10/posture/belt01/cmd`，裝置回 `WIFI_LIST:` 清單到 `t10/posture/belt01`；送 `CMD_SET_WIFI:<ssid>|<password>` 試連新 Wi-Fi 15 秒，成功寫入 Preferences 並回 `WIFI_SWITCH_OK:<ssid>`，失敗自動退回原 Wi-Fi 並回 `WIFI_SWITCH_FAIL`。本模組原本沒有下行 topic，新增下行 topic `t10/posture/belt01/cmd`（既有 topic `t10/posture/<DEVICE_ID>` + `/cmd`）；掃描/切換結果回傳到既有狀態 topic `t10/posture/belt01`。既有 payload 不變。配網完成後請站直 3 秒完成開機校準（馬達短震表示校準完成）。

- **重置配網**：長按 BOOT 鍵（GPIO0）3 秒，清除所有配網紀錄並重啟進配網。
- **安全注意**：遠端切換的密碼經公開 MQTT broker（broker.emqx.io）傳輸，展示／家用可接受；客戶正式部署建議改私有 broker。
- ESP32 只支援 2.4 GHz Wi-Fi，配網時請選 2.4 GHz 網路。

## 檔案說明

| 檔案 | 說明 |
| --- | --- |
| `T10彎腰姿勢提醒.ino` | 韌體主程式（Arduino IDE 直接開啟即可編譯上傳） |
| `docs/程式及步驟.md` | 程式及步驟說明文件：零件清單、接線表、IDE 設定、程式邏輯、測試方法與常見問題 |

本 repo 以韌體為主，另附 MQTT 網頁儀表板 `index.html`。

## 網頁儀表板

- 線上儀表板（須先開 GitHub Pages）：https://tsengmo.github.io/t10-posture-reminder/
- 訂閱 MQTT Topic `t10/posture/belt01`（`wss://broker.emqx.io:8084/mqtt`），每 10 秒更新一次累計提醒次數；無資料時顯示 `--`。
- 韌體預設 Broker 為公開 `broker.emqx.io`（`MQTT_IP`），與儀表板相同；Wi-Fi 用下方三層配網，免改程式。韌體只上傳提醒次數 `{"alert": N}`，不傳即時彎腰角度。

## 硬體接線

### 零件清單

| 零件 | 數量 | 備註 |
| --- | --- | --- |
| ESP32 DevKit V1 開發板 | 1 | — |
| MPU6050 模組 | 1 | I2C，VCC / GND / SDA / SCL |
| 震動馬達（硬幣型） | 1 | — |
| S8050 NPN 電晶體 | 1 | 放大驅動電流（ESP32 GPIO 輸出電流不足以直接驅動馬達） |
| 1kΩ 電阻 | 1 | 電晶體基極限流 |
| 腰帶或固定夾 | 1 | 自備，將模組固定於腰部 |

### 接線表

| 零件端 | 接到 ESP32 | 說明 |
| --- | --- | --- |
| MPU6050 VCC | 3.3V | — |
| MPU6050 GND | GND | — |
| MPU6050 SDA | GPIO 21 | I2C SDA（程式 `Wire.begin(21, 22)`） |
| MPU6050 SCL | GPIO 22 | I2C SCL |
| 震動馬達 + | 3.3V | — |
| 震動馬達 − | 電晶體 C（集極） | 電晶體 E → GND |
| 電晶體 B（基極） | GPIO 25 | 中間串 1kΩ 電阻（程式 `PIN_MOTOR = 25`） |

接線注意事項：

1. S8050 平面朝自己時，腳位由左至右為 E、B、C（左 E、中 B、右 C）。
2. 將 MPU6050 固定於腰帶後側，晶片面朝外。
3. 震動馬達務必經 S8050 電晶體驅動，不可直接接 GPIO。

## 使用方式 / 安裝步驟

### 1. 安裝 Arduino IDE 與函式庫

1. 安裝 Arduino IDE，並安裝 ESP32 開發板支援套件。
2. 於「工具 → 開發板」選擇 **ESP32 Dev Module**；選擇正確的連接埠，上傳速度設為 **115200**。
3. 於函式庫管理員安裝以下函式庫：
   - **MPU6050**（作者 Arduino and PI）
   - **PubSubClient**（MQTT 用戶端）
   - **WiFiManager**（作者 tzapu，三層配網用）
   - `Wire.h`、`WiFi.h` 為 ESP32 內建，無需另外安裝。

### 2. 修改必改設定（上傳前必做）

開啟 `T10彎腰姿勢提醒.ino`，修改檔案上方「必改設定」區的佔位符：

```cpp
const WifiCred DEFAULT_WIFI_LIST[] = {
  { "YOUR_WIFI_SSID", "YOUR_WIFI_PASSWORD" },  // 預設清單（placeholder 自動跳過；真密碼勿推公開 repo）
};
const char* MQTT_IP   = "broker.emqx.io";  // 改為實際 MQTT Broker IP
const char* DEVICE_ID = "belt01";    // 裝置編號，多台裝置請各自編號
```

- Wi-Fi 僅支援 **2.4 GHz**（ESP32 不支援 5 GHz），請確認連線的 SSID 為 2.4 GHz 頻段。
- 檔案內的 `YOUR_WIFI_SSID`、`YOUR_WIFI_PASSWORD` 為佔位符會自動跳過，不改也能用配網熱點／儀表板遠端切換設定 Wi-Fi；切勿將含有真實密碼的程式碼公開推送。

### 3. 上傳與校準

1. 依接線表完成接線，將 MPU6050 固定於腰帶後側。
2. 以 USB 連接 ESP32，於 Arduino IDE 編譯並上傳。
3. 開機後**保持站直 3 秒**：程式會取 30 次角度讀值（每 100 ms 一次）求平均，作為站直基準角度 `upPitch`，並以馬達短震 200 ms 表示校準完成；序列監控視窗（115200 baud）會顯示 `站直基準角度 = …`。

### 4. 運作邏輯

| 參數 | 預設值 | 說明 |
| --- | --- | --- |
| `BEND_DEG` | 45° | 目前角度與站直基準相差超過 45° 視為彎腰 |
| `BEND_MS` | 5000 ms | 彎腰持續 5 秒才提醒 |
| `ALERT_MS` | 10000 ms | 兩次提醒至少間隔 10 秒（防連續誤報） |

- 彎腰持續達標 → 震動馬達震動 1 秒，序列輸出 `彎腰太久!`，提醒次數 `alertCount` +1。
- 站回直立後重新計時；再次彎腰需重新持續 5 秒才會提醒。
- 每 10 秒經 MQTT 上傳一次提醒次數。

### MQTT

- Broker：`MQTT_IP`（預設 `broker.emqx.io`），埠號 **1883**；用戶端 ID 為 `DEVICE_ID`（預設 `belt01`）。
- 主題：`t10/posture/<DEVICE_ID>`（預設 `t10/posture/belt01`）。
- 承載（Payload）：`{"alert": <提醒次數>}`，每 10 秒上傳一次；程式會在斷線時自動重連。

### 5. 測試方法

1. 開機後站直 3 秒，確認序列出現 `站直基準角度 = …`。
2. 慢慢彎腰超過 45° 並停留 5 秒 → 馬達應震動。
3. 站回直立再彎腰，確認兩次提醒間隔 10 秒的邏輯。
4. 模擬搬抬 1 分鐘，統計序列中的提醒次數。

### 常見問題

| 問題 | 處理方式 |
| --- | --- |
| 角度判斷不準或方向相反 | 程式以「站直時」為基準自動校準；重開機時務必確實站直 3 秒 |
| 震動馬達不轉 | ESP32 GPIO 輸出電流不足，務必經 S8050 電晶體驅動；檢查 3.3V 供電 |
| 老是誤提醒 | 調大 `BEND_DEG`（如 50）或 `BEND_MS` |

### 延伸應用

- 可加 OLED 顯示今日提醒次數。
- 體重量測資料自動帶入，需另與示範案平台（翔安生醫、利善美）確認介面。
- 本題為進階選題（跨學期延續），建議先完成 T7/T8 等題目再挑戰。

## 技術棧

- **硬體**：ESP32 DevKit V1、MPU6050（I2C）、硬幣型震動馬達、S8050 NPN 電晶體、1kΩ 電阻
- **韌體**：Arduino（C++）、Arduino IDE
- **函式庫**：MPU6050（Arduino and PI）、PubSubClient、WiFiManager（tzapu）、Wire、WiFi
- **通訊**：Wi-Fi 2.4 GHz、MQTT（1883，`t10/posture/<DEVICE_ID>`，JSON 承載 `{"alert": N}`）

## 展示與下載

- 下載最新版（APK／EXE）：https://github.com/tsengmo/t10-posture-reminder/releases/latest
