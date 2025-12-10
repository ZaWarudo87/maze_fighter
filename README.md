# maze_fighter
This is our final project for the course Intro. to Network Programming.

---

# TODO
執行目前專案方式，請見[這裡](#scripts)。

## 目前進度
- 底層 socket 通訊正常運作
- 遊戲渲染那邊 OK 對吧
- 遊戲邏輯也差不多了對吧

## 代辦事項
- 將遊戲邏輯串進 server
- 遊戲畫面渲染串到 client
- 確認能在不同主機執行

### 工作流程
1. 到一個新的地方，把這個專案 clone 下來（`git clone https://github.com/ZaWarudo87/maze_fighter.git`）
2. 將檔案根據[專案結構](#專案結構)分類歸位
3. 修改 `Makefile`，並執行 `make` 確保檔案搬家沒問題
4. Ctrl+F 搜尋 `[TODO]`
   - TODO 都在 `server/GameServer.cpp` 跟 `client/GameClient.cpp` 裡面
5. 根據 TODO 的要求，在那邊呼叫對應函式
6. `make` 確認能編譯過，參考 [scripts](#scripts) 說明去執行專案，看是否正常運作
7. 檢查 `.gitignore`，確認電腦上的大便不會被推送上 GitHub
8. 好耶，會動了對吧，推上來:D

## 專案結構
### client
跟 client 有關的 `cpp` 都放這，`main.cpp` 會負責啟動 client。

- GameClient
  - 主要 client TCP/UDP socket 連線邏輯

### docker
放可以執行這個專案的容器 docker files 及其資料。
由 AI 生成的。

### include
所有 `h` 都放這，還有 `Make.defines` 也在這，這樣 `Makefile` 比較好抓。

### lib
不論是 server 還是 client 都會需要呼叫的功能，它們的 `cpp` 或 `c` 放這。

- Signal (SignalWrap)
  - 從 unp 那邊偷來的
- SocketWrap
  - 基本的 TCP/UDP send/receive 工具，以及 Ctrl+C handler。

### obj
make 編譯出來的 `o` 都會長在這。

### scripts
用來啟動 docker 的好工具們~~因為我也不會用 docker~~。
由 AI 生成的。

#### 主要用法
1. 準備映像檔
   ```bash
   ./scripts/build.sh
   ```
2. 啟動 server
   ```bash
   ./scripts/run_server.sh
   ```
3. 跑 client
   ```bash
   ./scripts/run_client.sh [server_ip] [port] [nickname]
   ```
4. 關閉 server
   ```bash
   ./scripts/stop_server.sh
   ```

#### 詳細用法
這些是 AI 打給我的：
1. 建立映像檔
    ```bash
    chmod +x scripts/*.sh
    ./scripts/build.sh
    ```
2. 啟動 Server
    ```bash
    ./scripts/run_server.sh [port] [debug]
    # 例如: ./scripts/run_server.sh 8080 1
    ```
3. 啟動 Client（可多個終端機開）
    ```bash
    ./scripts/run_client.sh [server_ip] [port] [nickname]
    # 例如: ./scripts/run_client.sh 127.0.0.1 8080 player1
    ```
4. 查看 Server 日誌
    ```bash
    ./scripts/logs.sh
    ```
5. 停止 Server
    ```bash
    ./scripts/stop_server.sh
    ```
6. 推送到 Docker Hub
    ```bash
    docker login
    ./scripts/push.sh <your_dockerhub_username>
    ```
7. 在其他機器拉取
    ```bash
    ./scripts/pull.sh <dockerhub_username>
    ```

### server
跟 server 有關的 `cpp` 都放這，`main.cpp` 會負責啟動 server。

- GameRoom
  - 記錄一間遊戲房間裡該有的資料
  - 內含遊戲中玩家資訊
- GameServer
  - 記錄所有玩家去向
  - 主要 server TCP/UDP 架設邏輯
  - 管理排隊隊伍、所有房間
  - ~~因為我後來放棄人生，直接丟給 AI debug，所以這裡有點雜亂，抱歉~~