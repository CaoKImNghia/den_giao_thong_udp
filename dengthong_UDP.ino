#include <WiFi.h>
#include <WiFiUdp.h>

// --- THÔNG TIN WIFI ---
const char* ssid     = "ESP32-Traffic-Control";
const char* password = "12345678";

WiFiServer server(80);
WiFiUDP udp;

// --- CẤU HÌNH UDP ---
IPAddress broadcastIP(255, 255, 255, 255);
unsigned int localPort = 4210;

// --- CHÂN GPIO ---
const int ledDo   = 16;
const int ledVang = 17;
const int ledXanh = 18;

// --- TRẠNG THÁI ĐÈN ---
// 0: Đỏ, 1: Vàng, 2: Xanh
int currentLightState = 0; 

unsigned long lastUdpSend = 0;

void setup() {
  Serial.begin(115200);

  pinMode(ledDo, OUTPUT);
  pinMode(ledVang, OUTPUT);
  pinMode(ledXanh, OUTPUT);

  // Khởi tạo trạng thái ban đầu
  updatePhysicalLeds();

  // Phát WiFi
  WiFi.softAP(ssid, password);
  Serial.println("");
  Serial.print("Web Server IP: ");
  Serial.println(WiFi.softAPIP());
  
  server.begin();
  udp.begin(localPort);
}

void loop() {
  unsigned long now = millis();

  // --- PHẦN 1: GỬI TÍN HIỆU UDP (V2X) ---
  // Giữ nguyên việc gửi mỗi 100ms để các thiết bị khác (xe) cập nhật tức thời
  if (now - lastUdpSend >= 100) {
    lastUdpSend = now;
    // Gửi time = 0 vì đã bỏ chức năng đếm ngược
    String msg = "{\"light\":" + String(currentLightState) + ", \"time\":0}";
    udp.beginPacket(broadcastIP, localPort);
    udp.print(msg);
    udp.endPacket();
  }

  // --- PHẦN 2: WEB SERVER & ĐIỀU KHIỂN ---
  WiFiClient client = server.available();
  if (client) {
    String currentLine = "";
    String header = "";
    
    while (client.connected()) {
      if (client.available()) {
        char c = client.read();
        header += c;
        if (c == '\n') {
          if (currentLine.length() == 0) {
            
            // XỬ LÝ LỆNH ĐIỀU KHIỂN TỪ URL
            if (header.indexOf("GET /RED") >= 0) {
              currentLightState = 0;
            } else if (header.indexOf("GET /YELLOW") >= 0) {
              currentLightState = 1;
            } else if (header.indexOf("GET /GREEN") >= 0) {
              currentLightState = 2;
            }
            
            // Cập nhật đèn LED vật lý ngay lập tức
            updatePhysicalLeds();

            // PHẢN HỒI HTML
            client.println("HTTP/1.1 200 OK");
            client.println("Content-type:text/html; charset=utf-8");
            client.println("Connection: close");
            client.println();

            client.println("<!DOCTYPE html><html>");
            client.println("<head><meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">");
            client.println("<style>");
            client.println("body { font-family: sans-serif; text-align: center; margin-top: 20px;}");
            client.println(".circle { height: 80px; width: 80px; border-radius: 50%; display: inline-block; margin: 10px; opacity: 0.2; border: 2px solid #555;}");
            client.println(".active { opacity: 1; box-shadow: 0 0 20px 5px;}");
            client.println(".red { background-color: red; } .yellow { background-color: yellow; } .green { background-color: green; }");
            client.println(".btn { display: block; width: 200px; margin: 15px auto; padding: 15px; font-size: 18px; color: white; text-decoration: none; border-radius: 10px; font-weight: bold;}");
            client.println(".btn-red { background-color: #d32f2f; } .btn-yellow { background-color: #fbc02d; color: black; } .btn-green { background-color: #388e3c; }");
            client.println("</style></head>");
            
            client.println("<body><h1>V2X MANUAL CONTROL</h1>");
            
            // Hiển thị trạng thái đèn hiện tại
            String rClass = (currentLightState == 0) ? "active" : "";
            String yClass = (currentLightState == 1) ? "active" : "";
            String gClass = (currentLightState == 2) ? "active" : "";
            
            client.println("<div>");
            client.println("<div class='circle red " + rClass + "'></div>");
            client.println("<div class='circle yellow " + yClass + "'></div>");
            client.println("<div class='circle green " + gClass + "'></div>");
            client.println("</div>");
            
            // Các nút nhấn điều khiển
            client.println("<hr><p>CHỌN TRẠNG THÁI ĐÈN:</p>");
            client.println("<a href=\"/RED\" class=\"btn btn-red\">BẬT ĐÈN ĐỎ</a>");
            client.println("<a href=\"/GREEN\" class=\"btn btn-green\">BẬT ĐÈN XANH</a>");
            client.println("<a href=\"/YELLOW\" class=\"btn btn-yellow\">BẬT ĐÈN VÀNG</a>");
            
            client.println("<p>UDP Port: " + String(localPort) + "</p>");
            client.println("</body></html>");
            client.println();
            break;
          } else {
            currentLine = "";
          }
        } else if (c != '\r') {
          currentLine += c;
        }
      }
    }
    client.stop();
  }
}

void updatePhysicalLeds() {
  digitalWrite(ledDo, (currentLightState == 0) ? HIGH : LOW);
  digitalWrite(ledVang, (currentLightState == 1) ? HIGH : LOW);
  digitalWrite(ledXanh, (currentLightState == 2) ? HIGH : LOW);
}