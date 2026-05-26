#include <Arduino.h>
#include <WebServer.h>
#include <WiFi.h>

#include "chef.h"
#include "webpage_server.h"
#include "utils.h"
#include "screen.h"

namespace {

    WebServer server(80);
    int activeRecipeIndex = -1;

    String htmlEscape(const char *text) {
        String escaped;
        while (*text) {
            const char c = *text++;
            switch (c) {
                case '&':
                    escaped += F("&amp;");
                    break;
                case '<':
                    escaped += F("&lt;");
                    break;
                case '>':
                    escaped += F("&gt;");
                    break;
                case '"':
                    escaped += F("&quot;");
                    break;
                case '\'':
                    escaped += F("&#39;");
                    break;
                default:
                    escaped += c;
                    break;
            }
        }
        return escaped;
    }

    void sendRecipeClick(int recipeIndex) {
        if (recipeIndex < 0 || recipeIndex >= recipeCount) {
            server.send(404, "text/plain", "unknown recipe");
            return;
        }

        activeRecipeIndex = recipeIndex;

        if (state == IDLE){
            Serial.printf("%s clicked\n", recipes[recipeIndex].title);
            mix(recipeIndex);
        }else{
            Serial.printf("Cannot start %s; busy\n", recipes[recipeIndex].title);
        }
        server.send(200, "text/plain", recipes[recipeIndex].title);
    }

    void sendCancelClick() {
        Serial.println("cancel clicked");
        activeRecipeIndex = -1;
        forceStop();
        server.send(200, "text/plain", "cancel");
    }

    void sendPurgeClick() {
        if (state == IDLE){
            Serial.println("purge clicked");
            purge();
        }else{
            Serial.println("Cannot purge; busy");
        }
        server.send(200, "text/plain", "purge");
    }

    void sendState() {
        server.send(200, "text/plain", state == IDLE ? "idle" : "busy");
    }

    void handleRoot() {
        const bool isBusy = state != IDLE;
        if (!isBusy) activeRecipeIndex = -1;

        String page;
        page.reserve(2048 + static_cast<size_t>(recipeCount) * 120);
        page += F("<!doctype html><html><head><meta charset='utf-8'>");
        page += F("<meta name='viewport' content='width=device-width, initial-scale=1'>");
        page += F("<title>Cocktailinator</title>");
        page += F("<style>");
        page += F("body{font-family:Arial,sans-serif;margin:0;min-height:100vh;display:grid;place-items:center;background:#111;color:#fff;}");
        page += F(".panel{width:min(92vw,560px);display:grid;gap:12px;padding:24px;border-radius:16px;background:#1d1d1d;box-shadow:0 12px 40px rgba(0,0,0,.35);}");
        page += F(".grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px;}");
        page += F("button{padding:14px 18px;font-size:18px;border:0;border-radius:12px;background:#2f80ed;color:white;cursor:pointer;min-height:56px;}");
        page += F("button:hover{background:#56a0ff;}");
        page += F(".disabled{background:#666 !important;color:#cfcfcf !important;cursor:not-allowed !important;}");
        page += F(".active{background:#90ee90 !important;color:#0b3d0b !important;}");
        page += F(".cancel{background:#555;}.cancel:hover{background:#777;}");
        page += F(".purge{background:#b45309;}.purge:hover{background:#d97706;}");
        page += F("</style></head><body><div class='panel'><div class='grid'>");

        for (int i = 0; i < recipeCount; i++) {
            page += F("<button id='recipe-");
            page += i;
            page += F("' class='recipe");
            if (isBusy) page += F(" disabled");
            if (isBusy && activeRecipeIndex == i) page += F(" active");
            page += F("' onclick=\"sendRecipe(");
            page += i;
            page += F(")\">");
            page += htmlEscape(recipes[i].title);
            page += F("</button>");
        }

        page += F("<button class='cancel' onclick=\"sendCancel()\">cancel</button>");
        page += F("<button class='purge");
        if (isBusy) page += F(" disabled");
        page += F("' onclick=\"sendPurge()\">purge</button>");
        page += F("</div></div><script>");
        page += F("var isBusy=");
        page += isBusy ? F("true") : F("false");
        page += F(";");
        page += F("function applyBusy(busy,clickedIndex){isBusy=busy;document.querySelectorAll('button:not(.cancel)').forEach((b)=>{b.classList.toggle('disabled',busy);b.disabled=busy;});if(!busy){document.querySelectorAll('.active').forEach((b)=>b.classList.remove('active'));activeRecipeIndex=-1;return;}const r=document.getElementById('recipe-'+clickedIndex);if(r){r.classList.add('active');r.classList.remove('disabled');r.disabled=false;activeRecipeIndex=clickedIndex;}} ");
        page += F("function sendRecipe(index){applyBusy(true,index);fetch('/recipe/' + index).catch(()=>{});} ");
        page += F("function sendCancel(){fetch('/cancel').catch(()=>{});} ");
        page += F("function sendPurge(){fetch('/purge').catch(()=>{});} ");
        page += F("async function refreshState(){try{const response=await fetch('/state',{cache:'no-store'});const busy=(await response.text()).trim()!=='idle';if(busy!==isBusy){applyBusy(busy,activeRecipeIndex);}}catch(e){}} ");
        page += F("setInterval(refreshState,1000);refreshState(); ");
        page += F("</script></body></html>");

        server.send(200, "text/html", page);
    }

}

void webpageServerBegin(const char *wifiSsid, const char *wifiPassword) {
    WiFi.mode(WIFI_STA);
    IPAddress localIP(192, 168, 7, 13);
    IPAddress gateway(192, 168, 7, 1);
    IPAddress subnet(255, 255, 255, 0);
    IPAddress dns1(192, 168, 7, 1);
    WiFi.config(localIP, gateway, subnet, dns1);
    WiFi.begin(wifiSsid, wifiPassword);

    Serial.print("Connecting to Wi-Fi: ");
    Serial.println(wifiSsid);

    unsigned long startTime = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startTime < 20000) {
        delay(250);
        Serial.print('.');
    }
    Serial.println();

    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("Wi-Fi connection failed.");
        return;
    }

    Serial.print("Wi-Fi connected. IP address: ");
    Serial.println(WiFi.localIP());
    drawStr0(WiFi.localIP().toString().c_str());

    server.on("/", handleRoot);
    server.on("/cancel", sendCancelClick);
    server.on("/purge", sendPurgeClick);
    server.on("/state", sendState);
    for (int i = 0; i < recipeCount; i++) {
        const int recipeIndex = i;
        String route = String("/recipe/") + recipeIndex;
        server.on(route.c_str(), [recipeIndex]() { sendRecipeClick(recipeIndex); });
    }
    server.onNotFound([]() { server.send(404, "text/plain", "Not found"); });

    server.begin();
}

void webpageServerLoop() {
    server.handleClient();
}