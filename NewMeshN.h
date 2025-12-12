

#include <ESP8266WiFi.h>
#include <WebSocketsServer.h>
#include <ESP8266WebServer.h>
#include <WebSocketsClient.h>
#include <Hash.h>
#include <ESP8266httpUpdate.h>
#include <EEPROM.h>

//#include <lwip/lwip_napt.h>
//#include "lwip/app/dhcpserver.h"

#define NewMeshLib
unsigned long nowmillis=0;
void setup_AP(bool v);
#ifndef MQTTNOTREQUIRED
#include <PubSubClient.h>
void Mysubscribe(int id, int unsub = 0);
#endif
#include <time.h>
#include <TimeLib.h>
//#define QUOTE(...) #__VA_ARGS__
#define QUOTE(...) F(#__VA_ARGS__) 
#ifdef NURSECALLING
#define MESHNETWORK "MESH"
#pragma message "NNETWORK set"
#else
#define MESHNETWORK "MESH"
#endif
//#define ether86   //define this to use ethernet library
#ifdef ether86
#define USING_ENC28J60      true
#include <SPI.h>
#define CSPIN       15      // 5
#include <ENC28J60lwIP.h>
#define SHIELD_TYPE       "ESP8266_ENC28J60 Ethernet"
ENC28J60lwIP eth(CSPIN);
#include <ESP8266WiFi.h>
#endif
#ifdef ether86
using TCPClient = WiFiClient;
#endif
int ethercon=0;

#ifndef MQTTNOTREQUIRED
String mqtt_server[4] = {"27.54.182.52", "116.72.19.155", "123.201.110.114", "www.ask4token.com"};
WiFiClient espClient;

PubSubClient client(espClient);
unsigned long lastMsg = 0;
#define MSG_BUFFER_SIZE (500)
char msg[MSG_BUFFER_SIZE];
#endif
uint8_t gettime = 0;
//#ifdef ESPALEXAREQ
#include <Espalexa.h>
Espalexa espalexa;
void alphaChanged(EspalexaDevice *d);
//#endif
void sendAllDevices();
void handleBinUpdate(int local);
int disconnectcount = 0;
IPAddress apIP=IPAddress(0,0,0,0);
//#define DEBUG_WIFI_MULTI(...) do { (void)0; } while (0)
//#define DEBUG_WIFI_MULTI(...)
//#define dbgPrintln
//asdfasfas
#define debugmode
#ifndef dbgPrintln
#define DEBUG_WIFI_MULTI(fmt, ...) Serial.printf_P((PGM_P)PSTR(fmt), ##__VA_ARGS__)

void dbgPrintln(int lvl, String msg)
{
  Serial.println(msg);
}

void dbgPrintln(int lvl, int msg)
{
  Serial.println(msg);
}
#else
#define DEBUG_WIFI_MULTI(...)
#endif

String ID = String(ESP.getChipId());
String outTopic = "light-out/" + String(ESP.getChipId(), 16) + "/" + ID;

//#define USE_SERIAL Serial
//#define USE_SERIAL if(false) Serial
long wclienttimedelay=5000;

#include "PolledTimeout.h"
#include <limits.h>
#include <string.h>
#include <vector>

struct WifiAPEntry
{
  char *ssid;
  char *passphrase;
};

typedef std::vector<WifiAPEntry> WifiAPlist;

#ifndef WIFI_CONNECT_TIMEOUT_MS
#define WIFI_CONNECT_TIMEOUT_MS 5000
#endif

//! Default WiFi scan timeout in ms
#ifndef WIFI_SCAN_TIMEOUT_MS
#define WIFI_SCAN_TIMEOUT_MS 5000
#endif



WifiAPlist _APlist;
bool _firstRun = false;
unsigned long lastdecode=0;
char lastdecodestring[301];
void decodeString1(const char *msm, int isServer);
void decodeString(const char *msm, int isServer);
void callback(char *topic, byte *payload, unsigned int length);
void myrun();
/**
 * @brief Add Access Point
 * @param ssid
 *      WiFi SSID char array, max 32 characters + NULL character
 * @param passphrase
 *      WiFi password char array, max 63 characters + NULL character
 * @retval true
 *      Success
 * @retval false
 *      Failure
 */

/**
 * @brief Remove all Access Points from list
 */

uint8_t myrunmode = 0;
long myruntime = 0;
long netsoltime = 0;
uint8_t myruncount = 0;
int8_t scanResult;
String ssid;
int32_t rssi;
uint8_t encType;
uint8_t *bssid;
int32_t channel;
bool hidden;
uint8_t known[20];
uint8_t numNetworks = 0;
uint8_t myrunmodeindex = 0;

/**
 * @brief Check if AP exists in list
 * @param ssid
 *      WiFi SSID
 * @param passphrase
 *      WiFi Password
 * @return
 */
bool APlistExists(const char *ssid, const char *passphrase)
{
  if (!ssid || (*ssid == 0x00) || (strlen(ssid) > 32))
  {
    // Fail SSID too long or missing
#ifdef debugmode        
    DEBUG_WIFI_MULTI(("[WIFIM][APlistExists] No ssid or ssid too long\n"));
#endif    
    return false;
  }

  for (auto entry : _APlist)
  {
    if (!strcmp(entry.ssid, ssid))
    {
      if (!passphrase)
      {
        if (!strcmp(entry.passphrase, ""))
        {
          return true;
        }
      }
      else
      {
        if (!strcmp(entry.passphrase, passphrase))
        {
          return true;
        }
      }
    }
  }
  return false;
}

/**
 * @brief Remove all AP's from list
 */
void APlistClean(void)
{
  // Remove all entries from APlist
  for (auto entry : _APlist)
  {
    if (entry.ssid)
    {
      free(entry.ssid);
    }
    if (entry.passphrase)
    {
      free(entry.passphrase);
    }
  }

  _APlist.clear();
}

void cleanAPlist(void)
{
  APlistClean();
}

/**
 * @brief Check if Access Point exists in list
 * @param ssid
 *      WiFi SSID
 * @param passphrase
 *      WiFi Password
 * @retval true
 *      Success
 * @retval false
 *      Failure
 */
bool existsAP(const char *ssid, const char *passphrase)
{
  return APlistExists(ssid, passphrase);
}
bool APlistAdd(const char *ssid, const char *passphrase)
{
  WifiAPEntry newAP;

  if (!ssid || (*ssid == 0x00) || (strlen(ssid) > 32))
  {
    // Fail SSID too long or missing!
#ifdef debugmode            
    DEBUG_WIFI_MULTI(("[WIFIM][APlistAdd] No ssid or ssid too long\n"));
#endif    
    return false;
  }

  // For passphrase, max is 63 ascii + null. For psk, 64hex + null.
  if (passphrase && (strlen(passphrase) > 64))
  {
    // fail passphrase too long!
#ifdef debugmode            
    DEBUG_WIFI_MULTI(("[WIFIM][APlistAdd] Passphrase too long\n"));
#endif    
    return false;
  }

  if (APlistExists(ssid, passphrase))
  {
#ifdef debugmode            
    DEBUG_WIFI_MULTI(("[WIFIM][APlistAdd] SSID: %s already exists\n"), ssid);
#endif    
    return true;
  }

  newAP.ssid = strdup(ssid);

  if (!newAP.ssid)
  {
#ifdef debugmode            
    DEBUG_WIFI_MULTI(("[WIFIM][APlistAdd] Fail newAP.ssid == 0\n"));
#endif    
    return false;
  }

  if (passphrase)
  {
    newAP.passphrase = strdup(passphrase);
  }
  else
  {
    newAP.passphrase = strdup("");
  }

  if (!newAP.passphrase)
  {
#ifdef debugmode            
    DEBUG_WIFI_MULTI(("[WIFIM][APlistAdd] Fail newAP.passphrase == 0\n"));
#endif    
    free(newAP.ssid);
    return false;
  }

  _APlist.push_back(newAP);
#ifdef debugmode          
  DEBUG_WIFI_MULTI(("[WIFIM][APlistAdd] Add SSID: %s\n"), newAP.ssid);
#endif  
  return true;
}
bool addAP(const char *ssid, const char *passphrase)
{
  return APlistAdd(ssid, passphrase);
}

ESP8266WebServer server(80);
WebSocketsServer webSocket = WebSocketsServer(81);
WebSocketsClient webSocketClient;

#define EMMDBG_WIFI 1

uint8_t itemId = 0;
int16_t Vdate[20] = {0, 0, 0, 0, 0, 0};

unsigned char h2int(char c)
{
  if (c >= '0' && c <= '9')
  {
    return ((unsigned char)c - '0');
  }
  if (c >= 'a' && c <= 'f')
  {
    return ((unsigned char)c - 'a' + 10);
  }
  if (c >= 'A' && c <= 'F')
  {
    return ((unsigned char)c - 'A' + 10);
  }
  return (0);
}

String urldecode(String str)
{

  String encodedString = "";
  char c;
  char code0;
  char code1;
  for (int i = 0; i < str.length(); i++)
  {
    c = str.charAt(i);
    if (c == '+')
    {
      encodedString += ' ';
    }
    else if (c == '%')
    {
      i++;
      code0 = str.charAt(i);
      i++;
      code1 = str.charAt(i);
      c = (h2int(code0) << 4) | h2int(code1);
      encodedString += c;
    }
    else
    {

      encodedString += c;
    }

    //yield();
  }

  return encodedString;
}

String urlencode(String str)
{
  String encodedString = "";
  char c;
  char code0;
  char code1;
  char code2;
  if (str.length() == 0)
    return "";
  if (str == nullptr)
    return "";
  if (str == "null")
    return "";
  for (int i = 0; i < str.length(); i++)
  {
    c = str.charAt(i);
    if (c > 127)
      continue;
    if (c == ' ')
    {
      encodedString += '+';
    }
    else if (c == '.')
    {
      encodedString += '.';
    }
    else if (isalnum(c))
    {
      encodedString += c;
    }
    else
    {
      code1 = (c & 0xf) + '0';
      if ((c & 0xf) > 9)
      {
        code1 = (c & 0xf) - 10 + 'A';
      }
      c = (c >> 4) & 0xf;
      code0 = c + '0';
      if (c > 9)
      {
        code0 = c - 10 + 'A';
      }
      code2 = '\0';
      encodedString += '%';
      encodedString += code0;
      encodedString += code1;
      //encodedString+=code2;
    }
    //yield();
  }
  return encodedString;
}
/*
String urlencode(String str)
{
  String encodedString = "";
  char c;
  char code0;
  char code1;
  char code2;
  for (int i = 0; i < str.length(); i++)
  {
    c = str.charAt(i);
    if (c == ' ')
    {
      encodedString += '+';
    }
    else if (c == '.')
    {
      encodedString += '.';
    }
    else if (isalnum(c))
    {
      encodedString += c;
    }
    else
    {
      code1 = (c & 0xf) + '0';
      if ((c & 0xf) > 9)
      {
        code1 = (c & 0xf) - 10 + 'A';
      }
      c = (c >> 4) & 0xf;
      code0 = c + '0';
      if (c > 9)
      {
        code0 = c - 10 + 'A';
      }
      code2 = '\0';
      encodedString += '%';
      encodedString += code0;
      encodedString += code1;
      //encodedString+=code2;
    }
    //yield();
  }
  return encodedString;
}
*/
int connum=-1;
void debugdata(const char *buf)
{
  if (connum>=0) webSocket.sendTXT(connum,buf); 
}

#ifndef MASTERCONTROLLER
String getStar(int itemno)
{
  return (((myConfig.schedule[itemno].weekday & 0x01) == 0) ? "" : "*");
}
#endif
String hourmin(int timehour)
{
  return String((timehour / 60) % 24) + ":" + String((timehour % 60));
}

void sendFormData(int formno);

void copyString(char array[], String s, int sizearray)
{
  strcpy(array, s.substring(0, sizearray - 1).c_str());
}
void writeEpromS(String s, int address, int length)
{
  //
  int i;
  for (i = 0; i < s.length() && i < length; ++i)
  {
    EEPROM.write(address + i, s[i]);
  }
  for (; i < length; i++)
    EEPROM.write(address + i, 0);
}

void getFormData(const char *formdata, int socketnumber);

char *getCurrentStatus();

bool AmServer()
{
  if (ethercon==1)
  {
    return 1;
  }
  if (WiFi.status() == 3)
  {
    if (WiFi.SSID() == "NETSOL")
      return 0;
    else if (WiFi.SSID().startsWith(MESHNETWORK))
      return 0;
    else
      return 1;
  }
  else
    return 1;
}
bool amServer = 1;
char lastmsgsent[200];
unsigned long lastmsgsentat=0;

bool isConnected()
{
  if (ethercon==1) return true;
  if (WiFi.status()==WL_CONNECTED) return true;
  else return false;
  
}


int senddata(String cdata,String ip="",String url="")
{
  WiFiClient client;
  int httpPort = 80;
  if (WiFi.status()!=WL_CONNECTED) return 0;
  String host=WiFi.gatewayIP().toString();
#ifdef debugmode          
  DEBUG_WIFI_MULTI(("[sending to server via web]\n"));
#endif  
  if (!client.connect(host, httpPort)) {
    return 0;
  }
  
  if (cdata.indexOf("EVENT")<0) return 0;
  cdata.replace(" ","%20");
  String streamId="/send?c="+cdata;
  client.print("GET " + streamId + " HTTP/1.1\r\n" +
               "Host: " + String(host)  + "\r\n" +
               "Connection: close\r\n\r\n");
  unsigned long timeout = millis();
  while (client.available() == 0) {
    ESP.wdtFeed(); yield();
    if (millis() - timeout > 500) {
      client.stop();
      return 0;
    }
  }
  client.stop();
  return 1;
}

void sendToAll(const char *msg, int isServer)
{
  //isServer 0-add ID
  //isServer 2 - dont add ID
  String s;
#ifdef debugmode
    Serial.printf("Broadcasting3Here %s\r\n" , msg);
    Serial.printf("Broadcasting3Here %s\r\n" , lastmsgsent);
    
#endif    
  if (!strncmp(lastmsgsent,msg,199)){
    if (nowmillis-lastmsgsentat<1000  )
    {
      return;      
    }
  }
  lastmsgsentat=nowmillis;
  strncpy(lastmsgsent,msg,199);
#ifdef debugmode
    Serial.println("Broadcasting2Here ");
    
#endif    
  
  if (isServer != 2)
    s = ID + "=" + String(msg);
  else
    s = String(msg);
#ifdef debugmode
    Serial.println("Broadcasting1 Here " );
    
#endif    

/*    
  if (myConfig.machineid==1){
    if (webSocketClient.isConnected())
        webSocketClient.sendTXT(s.c_str());
  }
*/
//webSocketClient.setReconnectInterval(0)
  if (amServer)
  {
    //Seria
#ifdef debugmode
    Serial.printf("Broadcasting Here %s\r\n " , msg);
    
#endif    
    if (s.indexOf("EVENT:")<0 && s.indexOf("s")!=0) 
    webSocket.broadcastTXT(s.c_str());
#ifndef MQTTNOTREQUIRED
    if (isServer != 2)
    {

      if (client.connected())
      {
        //if (!msg.contains("update_status") && !msg.contains("room_"))
#ifdef debugmode        
        Serial.println("send to mqtt");
#endif        
        if (s.indexOf("update_status") < 0 && s.indexOf("room_connect") < 0)
          client.publish(outTopic.c_str(), msg);
      }
      else{
        
      }
    }
#endif
  }
  else
  {
#ifdef debugmode    
    Serial.println("Broadcasting To Server ");
#endif    
    //if ()
    {
      if (webSocketClient.isConnected() && isConnected())
        webSocketClient.sendTXT(s.c_str());
      else
      {        
        if (s.indexOf("EVENT:")<0) 
        webSocket.broadcastTXT(s.c_str());
        if (s.indexOf("EVENT:")>=0 ||  s.indexOf("s")==0) 
        {
          s=s+",Web";
          senddata(s.c_str());        
        }
      }

      //else
       // 
    }
  }

}

void sendToServer(String msg, int isServer)
{
  //isServer 0-add ID
  //isServer 2 - dont add ID
  String s;
  s = ID + "=" + msg;
  if (amServer)
  {
#ifdef debugmode    
    Serial.println("Am Server Decoding " + msg);
#endif    
    //decodeString2(s,0);
  }
  else
  {
#ifdef debugmode    
    Serial.println("Broadcasting To All " + msg);
#endif    
if (webSocketClient.isConnected() && isConnected())
    webSocketClient.sendTXT(s.c_str());    
        else  
    if (s.indexOf("EVENT:")<0)               
     webSocket.broadcastTXT(s.c_str());
  }

}

void deviceData(const char*formdata)
{
  /*

  DEVICE:id_base10 devicename id_base16
  DEVICE:deviceid devicename hexid
*/

  //String msg;
  if (strncmp(formdata,"DEVICES:",8)==0)
    formdata = formdata+8;
  //msg = "Working:";
  int formid = -1;
  char *command = strtok((char *)formdata, " ");
  //while (command != 0)
  int id10 = 0;
  char *devname;

  if (command != 0)
  {
    id10 = atoi(command);
    command = strtok(NULL, " ");
  }

  if (command != 0)
  {
    devname = command;
    command = strtok(NULL, " ");
  }
  //msg += "Device Found " + String(id10);
  char ext = 'T';
  if (command != 0)
  {
    ext = (*(char *)command);
    command = strtok(NULL, " ");
  }
#ifdef debugmode
  //Serial.println(msg);
#endif  
  espalexa.addDevice(id10, devname, ext);
#ifndef MQTTNOTREQUIRED
  if (client.connected())
    Mysubscribe(id10);
#endif
  //mqttsubscribe();
  return;
}
byte parsem = 0, parser = 0;
char parseMessages[10][301];
bool parseisServer[10];
void decodeString2(const char *msm, int isServer)
{
  //lastdecode=millis();
  if (nowmillis-lastdecode<1000 && strncmp(lastdecodestring,msm,300)==0)
  {
#ifdef debugmode        
        Serial.printf("Returning %s\r\n",msm);
#endif    
    return;      
  }
  lastdecode=nowmillis;
  strncpy(lastdecodestring,msm,300);

  if (parsem < 10)
  {
    /**/
    if (parsem>0 && parsem>parser){
      if (strncmp(parseMessages[parsem-1],msm,300)==0) return;
    }
    
    strncpy(parseMessages[parsem],msm,300);
    parseisServer[parsem++] = isServer;
  }
}
void parse_out_loop()
{
  if (parsem > parser)
  {
    decodeString1(parseMessages[parser], parseisServer[parser]);    
    parseMessages[parser][0] = 0;
    parseisServer[parser] = false;
    parser++;
  }
  if (parsem == parser and parsem > 0)
  {
    parsem = 0;
    parser = 0;
  }
}

#ifndef MQTTNOTREQUIRED
void Mysubscribe(int id, int unsub)
{
  char subscribe[50];
  strlcpy(subscribe, "light-in/", sizeof(subscribe));

  char myID[10];
  itoa(id, myID, 16);
  strlcat(subscribe, (char *)myID, sizeof(subscribe));
  strlcat(subscribe, "/", sizeof(subscribe));
  itoa(id, myID, 10);
  strlcat(subscribe, (char *)myID, sizeof(subscribe));
  if (unsub == 1)
    client.unsubscribe(subscribe);
  else
    client.subscribe(subscribe);
}

void removeAll()
{
  struct deviceStruct *d = espalexa.extradevices;
  while (d != nullptr)
  {
    if (d->id > 0)
    {
      Mysubscribe(d->id, 1);
    }
    d = d->next;
  }
}
void connectAll()
{
  struct deviceStruct *d = espalexa.extradevices;
  while (d != nullptr)
  {
    if (d->id > 0)
    {
      Mysubscribe(d->id, 0);
    }
    d = d->next;
  }
}
#endif

char subscribe[50];
char myID[10];

#ifdef NURSECALLING
#ifndef RS485
bool sendnow = true;
void ForwardSocketIO(String msm)
{
#ifdef WEBSOCKETIO  
  if (myConfig.socketio){
    if (webSocketIo.isConnected() && sendnow)
    {
      char *data = (char *)msm.c_str();
      if (strstr(data, "="))
        data = strstr(data, "=") + 1;
  #ifdef debugmode      
      Serial.println("Forward Socket IO " + String(data));
  #endif    
      sendnow = webSocketIo.sendEVENT(data);
      //delay(1);
      //free(data);
    }
  }
#endif  
}
#endif
#endif
#ifndef MQTTNOTREQUIRED
char ds[100];
void ForwardPublish(const char*msm)
{
  struct deviceStruct *d = espalexa.extradevices;
  
  while (d != nullptr)
  {
    if (d->id > 0)
    {
      //String ds=String(d->id);
      sprintf(ds,"%d=",d->id);
#ifdef debugmode        
        //Serial.printf("I am checking to %s msg is %s\r\n" ,ds, msm);
#endif        
      if (strncmp(msm,ds,strlen(ds))==0)
      {
        strlcpy(subscribe, "light-out/", sizeof(subscribe));
        itoa(d->id, myID, 16);
        strlcat(subscribe, (char *)myID, sizeof(subscribe));
        strlcat(subscribe, "/", sizeof(subscribe));
        itoa(d->id, myID, 10);
        strlcat(subscribe, (char *)myID, sizeof(subscribe));
        client.publish(subscribe, msm+strlen(ds));
#ifdef debugmode        
        //Serial.printf("I am sending to %s msg is %s\r\n" ,subscribe, msm+strlen(ds));
#endif        
        return;
      }
    }
    d = d->next;
  }
}
#endif
//int devicelist=0;
//extern void sendMessage(String msg,int socketnumber);
int devicelist = 0;
void decodeString1(const char *msm, int isServer)
{

  //String eqfound = "";
  //sendMessage("Decode string "+msm,0);
  //debugdata(msm);
  lastdecode=nowmillis;
  if (msm){
    int hexid=(long)strtol(msm, 0, 10);
    if (hexid>0){
      espalexa.updateDevice(hexid);      
    }
  }
  else return;
  if (strncmp(msm,"DEVICES:",8)==0)
  {
    deviceData(msm);
  }
  
  
  if (isServer == 1)
  {

/*    
    if (amServer == 0)
    {
#ifdef debugmode      
      Serial.println(F("Received by client from client ") + msms);
      Serial.println(F("I am forwarding to server"));
#endif
if (webSocketClient.isConnected() && WiFi.status()==WL_CONNECTED)      
      webSocketClient.sendTXT(msm);
      else {
        //senddata(msm);
      }
      return;
    }
    else
    {
#ifdef debugmode      
      Serial.println(F("Received by server from client ") + msms);
#endif     
      
      if (msms.startsWith("DEVICES:"))
      {
        //deviceList=deviceList+","+msm.substring(8);        
        deviceData(msm);
        //atoi(msm.substring(8))
        //espalexa.addDevice();
        //Serial.println("DEvice List found is "+deviceList);
      }
      if (msms.indexOf("update_status") < 0 && msms.indexOf("room_connect") < 0)
      {
#ifdef debugmode        
        Serial.println(F("I am forwarding to clients ") + msms);
#endif        
        webSocket.broadcastTXT(msm);
      }

      if (msms.startsWith("NDEVICELIST"))
      {       
#ifndef MQTTNOTREQUIRED
          //if (client.connected())
          //  removeAll();
#endif
        
        //espalexa.removeAllDevice();
        //devicelist=0;
        String msg = "DEVICES:" + ID + " " + String(myConfig.myDeviceName) + " " + String(myConfig.myDeviceIdentification);
        sendToAll(msg, 2);
        decodeString(msm, 0);
        return;
        //deviceList=ID;
      }
      else
      {
#ifdef NURSECALLING
#ifndef RS485
        if (msms.indexOf("update_status") > 0 || msms.indexOf("room_connect") > 0)
          ForwardSocketIO(msm);
#endif          
#endif
#ifndef MQTTNOTREQUIRED
        if (amServer==1){
          if (client.connected())
          {
            //mqtt.publish(outTopic,);

            if (msms.indexOf("update_status") < 0 && msms.indexOf("room_connect") < 0)
            {
  #ifdef debugmode            
              Serial.println(F("I am publishing here"));
  #endif            
              ForwardPublish(msm);
            }
            //client.publish(outTopic.c_str(),msm.c_str());
          }
        }
#endif
      }
    }
    */

  }
  else if (isServer == 0 || isServer == 2)
  {
#ifdef debugmode    
    Serial.println(F("Received by client from above ")  );
    Serial.println(msm);
    //Serial.println(ESP.getFreeHeap());
    //Serial.println(F("I am forwarding to clients ")+String(parsem-parser));    
#endif    
    debugdata(String("Received by Client from above ").c_str());
    debugdata(msm);
    if (strstr(msm,"EVENT:")) return;
    if (strstr(msm,"R1Gnull")) return;
    if (strncmp(msm,"NDEVICELIST",10)==0)
    {
      devicelist=0;
#ifndef MQTTNOTREQUIRED
        //if (client.connected())
        //  removeAll();
#endif
      //espalexa.removeAllDevice();
      String msg = "DEVICES:" + ID + " " + myConfig.myDeviceName + " " + String(myConfig.myDeviceIdentification);
      sendToAll(msg.c_str(), 2);
      //sendAllDevices();
      decodeString(msm, 0);
      return;
    }
  }
  
  char buf[1024];

  sprintf_P(buf, PSTR("%s="),ID);

  if (strncmp(msm,buf,strlen(buf))==0)
  {
    msm = msm+strlen(buf);//.substring((ID + "=").length());
    //eqfound = (ID + "=");
  }
  else
  {
/*    
    if (msms.indexOf("_ack"))
      decodeString(msm, 0);
    else if (msms == "DEVICECONNECTED")
      decodeString(msm, 0);
*/
#ifdef MASTERCONTROLLER  
  if (strncmp(msm,"s",1)==0){
    decodeString(msm,0);
  }
#endif  
#ifdef NURSECALLNEW  
  if (strncmp(msm,"j",1)==0){
    decodeString(msm,0);
  }
#endif  

    return;
  }
  //String msms=String(msm);  
#ifdef debugmode  
  Serial.printf("Message decoding2 for %s\r\n" , msm);
#endif
//sendToAll("Message decoding2 "+msm, 0);  
  if (!strncmp(msm,"SOCKETCLIENTCONNECTED",10))
  {
    devicelist=1;
    //sendToAll("DEVICELIST", 2);
  }
  else
  if (!strncmp(msm,"GS",2))
  {
#ifdef debugmode  
  Serial.printf("Message decoding4 for %s\r\n" , msm);
#endif
    char *msg = getCurrentStatus();
#ifdef debugmode  
  Serial.printf("Message decoding4 for %s\r\n" , msg);
#endif
    sendToAll(msg, 0);
  }
  else if (!strncmp(msm,"Reboot",7))  
  {
    ESP.restart();
  }
  else if (!strncmp(msm,"Reset",6))      
  {
    ESP.reset();
  }
  else if (!strncmp(msm,"Test",5))    
  //else if (msms == "Test")
  {
    sendFormData(0);
  }
  else if (!strncmp(msm,"RESPONSE:",9))    
  //else if (msms.startsWith("RESPONSE:"))
  {
    getFormData(msm, 2);
  }
  else if (!strncmp(msm,"UPDATE",7))    
  //else if (msms == "UPDATE")
  {
    ESP.wdtFeed();
    handleBinUpdate(1);
  }
  else
    decodeString(msm, 0);
}
int wscdisconnect = 0;
void webSocketEventClient(WStype_t type, uint8_t *payload, size_t length)
{
   // DEBUG_WIFI_MULTI(("[WSc] Event!\n"));

  switch (type)
  {
  case WStype_DISCONNECTED:
    //for()
    if (isConnected())
      wscdisconnect++;
    if (wscdisconnect > 10)
    {
      //if (WiFi.status()==3)
      //  WiFi.disconnect(true);
    }
    if (webSocket.connectedClients()>0 && wscdisconnect%5==0){
        //webSocket.clientIsConnected();
        //webSocket.disconnect();
    }

    if (wscdisconnect > 20 && !amServer)
    {
        wscdisconnect=0;
        //setup_AP(0);
    }

#ifdef debugmode            
    DEBUG_WIFI_MULTI("[WSc] Disconnected! %d\n",wscdisconnect);
#endif    
    break;
  case WStype_CONNECTED:
  {
#ifdef debugmode            
    DEBUG_WIFI_MULTI(("[WSc] Connected to url: %s\n"), payload);
#endif    
    wscdisconnect = 0;
    disconnectcount = 0;
    // send message to server when Connected
    if (webSocketClient.isConnected() && isConnected())
    webSocketClient.sendTXT("ESP");
    String msg = "DEVICES:" + ID + " " + String(myConfig.myDeviceName) + " " + String(myConfig.myDeviceIdentification);
    if (webSocketClient.isConnected() && isConnected())
    webSocketClient.sendTXT(msg);
    sendAllDevices();
    //devicelist=1;
    //decodeString2(ID+"=SOCKETCLIENTCONNECTED",0);
    //webSocketClient.sendTXT("DEVICELIST");
  }
  break;
  case WStype_TEXT:
    
    {
    //lastdecode=millis();
    //String rdatast=String((const char *)payload);
    debugdata(String("Received by webSocketClient").c_str());
    debugdata((const char *)payload);

    if (strstr((const char *)payload,"IGNORE:")) return;
    if (strstr((const char *)payload,"o")==(const char *)payload) return;
    if (strstr((const char *)payload,"R1G")==(const char *)payload) return;
#ifdef debugmode            
    DEBUG_WIFI_MULTI(("[WSc] get text: %s\n"), payload);    
#endif    
    if (amServer)
    {
#ifdef NURSECALLNEW  
  if (strncmp((const char *)payload,"j",1)==0){
    webSocket.broadcastTXT(payload);
  }
#endif  

    }
    else
    {
      if (strstr((const char *)payload,"EVENT:")==NULL)
      webSocket.broadcastTXT(payload);
    }    
    if (amServer==0){
      decodeString2((const char *)payload, 0);
    }      
    else{
      decodeString2((const char *)payload, 1);
    }
    
    }

    // send message to server
    // webSocketClient.sendTXT("message here");
    break;
  case WStype_BIN:
#ifdef debugmode          
    DEBUG_WIFI_MULTI(("[WSc] get binary length: %u\n"), length);
#endif    
    hexdump(payload, length);

    // send data to server
    // webSocketClient.sendBIN(payload, length);
    break;
  case WStype_PING:
    //lastdecode=millis();
    // pong will be send automatically
    //DEBUG_WIFI_MULTI(("[WSc] get ping\n"));
    break;
  case WStype_PONG:
    //lastdecode=millis();
    // answer to a ping we send
    //DEBUG_WIFI_MULTI(("[WSc] get pong\n"));
    break;
  }
}
byte ESPN[5] = {0,0,0,0,0};
//String gs="";
void webSocketEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length)
{

  switch (type)
  {
  case WStype_DISCONNECTED:
    if (connum==num) connum=-1;
    if(num<5)
    ESPN[num]=0;
#ifdef debugmode            
    DEBUG_WIFI_MULTI(("[%u] Disconnected!\n"), num);
#endif    
    break;
  case WStype_CONNECTED:
  {
    if (connum==-1) connum=num;
    if(num<5)
    ESPN[num] = 1;
    IPAddress ip = webSocket.remoteIP(num);
#ifdef debugmode            
    DEBUG_WIFI_MULTI(("[%u] Connected from %d.%d.%d.%d url: %s\n"), num, ip[0], ip[1], ip[2], ip[3], payload);
#endif    
    //gs=gs+"="+String(num)+"=";
    // send message to client
    //devicelist=1;
    //decodeString2(ID + "=DEVICECONNECTED", 0);
    webSocket.sendTXT(num, String("Connected:" + ID + ":1").c_str());
    //sendToAll(String("DEVICECONNECTEDTO:" + ID).c_str(),1);

  }
  break;
  case WStype_PING:
  case WStype_PONG:

    //lastdecode=millis();
  break;
  case WStype_TEXT:
  {
    //String rdatast=String((const char *)payload);
    if (connum==num) connum=-1;
    if (strstr((const char *)payload,"IGNORE:")) return;
    //if (rdatast.indexOf("IGNORE:")>=0) return;
#ifdef debugmode            
    DEBUG_WIFI_MULTI(("[%u] get Text: %s Server Connected %d Mem %d\n"), num, payload,webSocketClient.isConnected(),+ESP.getFreeHeap());
#endif    
    if(num<5)
    if ((char)payload[0] == 'E' && (char)payload[1] == 'S' && (char)payload[2] == 'P' && length == 3)
    {
      
      ESPN[num] = 2;
      devicelist=1;
      //sendToAll("DEVICELIST", 2);
      return;
    }

    if (amServer)
    {
      //if (rdatast.indexOf("EVENT:")>=0) 
#ifndef MQTTNOTREQUIRED
        if (amServer==1){
          //const char *msms=(const char *)payload;
          if (client.connected())
          {
            //if (msms.indexOf("update_status") < 0 && msms.indexOf("room_connect") < 0)
            {
  #ifdef debugmode            
              Serial.println(F("I am publishing here")+String(ESP.getFreeHeap()));
  #endif            
              ForwardPublish((const char *)payload);
  #ifdef debugmode            
              //Serial.println(F("done publishing ")+String(ESP.getFreeHeap()));
  #endif            
            }
          }
        }
#endif
#ifdef WEBSOCKETIO    
    //debugdata()    
#ifdef NURSECALLING      
#ifndef RS485
        if ((strstr((const char *)payload,"update_status")) || (strstr((const char *)payload,"room_connect")))
          ForwardSocketIO(String((const char *)payload));
#endif          
#endif
//    if (webSocketIo.isConnected())
//      webSocketIo.sendEVENT((const char *)payload);
#endif

      if (strstr((const char *)payload,"EVENT:") || (*(const char *)payload=='s')) 
      {
        if (webSocketClient.isConnected() && isConnected())      
          webSocketClient.sendTXT(payload);
        //publish
        return;
      }
      if (strstr((const char *)payload,"EVENT:")==NULL)
      webSocket.broadcastTXT(payload);            
      //decodeString2((const char *)payload, 1);
      //return;
      //return;
    }    
    else
    {
      if (webSocketClient.isConnected() && isConnected())      
      {
        webSocketClient.sendTXT(payload);
        return;
      }
      else
      {
        if (strstr((const char *)payload,"EVENT:")==NULL)
          webSocket.broadcastTXT(payload);            
          if (strstr((const char *)payload,"EVENT:")) 
            senddata((const char *)payload);        
      }
    }
      //
    
    //"GS"
    //if ()
    //gs = gs + "=" + String(num) + "=";
    //lastdecode=millis();
    
    //if (rdatast.startsWith("IGNORE:")) return;
    decodeString2((const char *)payload, 1);    
  }
    break;
  }
}

bool laststate = 1;
void setup_AP(bool v = 0)
{
  //
  if (v == laststate)
    return;
  laststate = v;
  //WiFi.softAPdisconnect(true);
  uint8_t gw = 5;
  uint8_t gw1 = 192;
  uint8_t gw2 = 168;
  if (isConnected())
  {
    gw = WiFi.gatewayIP()[2];
    gw1 = WiFi.gatewayIP()[0];
    gw2 = WiFi.gatewayIP()[1];
  }

  uint octet3 =100+ myConfig.machineid;
  //if (gw<100) 
  if (octet3>250) octet3=gw+1;
  if (!octet3)
  {
    octet3++;
  }
  if (v == 0)
  {
    octet3 = 6;
  }
  apIP=IPAddress(192,
                 168,
                 octet3,
                 1);
  IPAddress apGateway(apIP);
  IPAddress apSubmask(255, 255, 255, 0);
  //WiFi.mode(WIFI_AP_STA);
  WiFi.softAPdisconnect(true);
  WiFi.softAPConfig(apIP, apGateway, apSubmask);
  char _mesh_ssid[32];
  uint8_t mac[6];
  if (v == 0)
  {
    WiFi.softAP(String("NETSOLDEV"+String(myConfig.machineid)).c_str(), "Netsol@123", (myConfig.machineid%10)+1, v, 4);
    //dbgPrintln(1, "Initialized AP as   IP '" + apIP.toString() + "' Netsol Netsol@123");
  }
  else
  {
    //if (myConfig.machineid>0)
    //WiFi.softAP(MESHNETWORK+String(myConfig.machineid), "MESHPASSWORD", WiFi.channel(), 0, 1);
    //else
    //WiFi.softAP(MESHNETWORK+String(myConfig.machineid), "MESHPASSWORD", WiFi.channel(), 0, 1);
    WiFi.softAP(String(MESHNETWORK+String(myConfig.asccode)+String(myConfig.machineid)).c_str(), "MESHPASSWORD", (myConfig.machineid%10)+1, 0, 4);
    //WiFi.softAP(String(MESHNETWORK+String(myConfig.asccode)).c_str(), "MESHPASSWORD", (myConfig.machineid%10)+1, 0, 4);
    dbgPrintln(1, "Initialized AP as MeshNetwork  IP '" + apIP.toString() + "' MESHPASSWORD");
  }
}

WiFiEventHandler gotIpEventHandler, disconnectedEventHandler, SoftAPModeStationDisconnected, SoftAPModeStationConnected;

byte ssidconnected=0;
void connectWiFiEvents()
{

  SoftAPModeStationConnected = WiFi.onSoftAPModeStationConnected([](const WiFiEventSoftAPModeStationConnected &event)
                                                                 {
#ifdef debugmode                                                                   
                                                                   Serial.println("Node Connected ***");
#endif                                                                   
                                                                 });

  SoftAPModeStationDisconnected = WiFi.onSoftAPModeStationDisconnected([](const WiFiEventSoftAPModeStationDisconnected &event)
                                                                       {
#ifdef debugmode                                                                         
                                                                             Serial.println("Node isdisconnected ************************");
                                                                             //if ()
#endif                                                                             
                                                                       });

  gotIpEventHandler = WiFi.onStationModeGotIP([](const WiFiEventStationModeGotIP &event)
                                              {
                                                IPAddress ipipad;
#ifdef debugmode                                                                         
                                                                             Serial.println("Gotip ************************");
#endif                                                                             
                                                ipipad = WiFi.localIP();
                                                //apIP
                                                //if ()
                                                if (ipipad[0] <= 0)
                                                {
                                                  WiFi.disconnect();
                                                  return;
                                                }
                                                if (WiFi.SSID() == myConfig.mySSID)
                                                {
                                                  ssidconnected=0;
                                                  String ipad = myConfig.myIP;
                                                  String netm = myConfig.myNetmask;
                                                  String gatw = myConfig.myGateway;
                                                  IPAddress ipipad, ipnetm, ipgatw,ipdns;
                                                  ipdns.fromString("8.8.8.8");
                                                  if (ipipad.fromString(ipad.c_str()) == 1 && ipnetm.fromString(netm.c_str()) == 1 && ipgatw.fromString(gatw.c_str()) == 1)
                                                  {
                                                    //Serial.println("Config set to ip "+ipipad.toString()+" netm "+ipnetm.toString()+" gate "+ipgatw.toString());
                                                    if (ipipad[0] > 0)
                                                      WiFi.config(ipipad, ipgatw, ipnetm, ipgatw,ipdns);
                                                  }
                                                }
                                                //if (laststate==0)
                                                setup_AP(1);
                                                
#ifdef debugmode                                                
                                                Serial.print("SSID Found ");
                                                Serial.print(WiFi.SSID());
                                                Serial.print(" Station connected, IP: ");
                                                Serial.println(WiFi.localIP());
#endif                                                
                                                amServer = AmServer();
                                                if (WiFi.SSID().startsWith(MESHNETWORK) || WiFi.SSID() == "NETSOL"  )
                                                {
                                                  if (WiFi.SSID() == "NETSOL")
                                                    netsoltime = nowmillis;
                                                  else
                                                    netsoltime = 0;
                                                  if (webSocketClient.isConnected()) webSocketClient.disconnect();
                                                  //webSocketClient.disconnect();
                                                  webSocketClient.begin(WiFi.gatewayIP(), 81, "/");
                                                  webSocketClient.onEvent(webSocketEventClient);
                                                  webSocketClient.setReconnectInterval(2000);
                                                  webSocketClient.enableHeartbeat(3000, 3000, 2);
                                                  
#ifdef debugmode                                                            
                                                  Serial.println("Connecting to socket " + String(WiFi.gatewayIP().toString()) + " on port " + String(81));
                                                    //Serial.println("Path is  " + String(path));
#endif                                                    
                                                }
                                                else
                                                {

#ifndef MQTTNOTREQUIRED
                                                  if (amServer==1){
                                                    client.setServer("www.ask4token.com", 1883);
#ifdef debugmode                                                            
                                                    Serial.println("Connecting to mqtt ");                                                    
#endif                                                    
                                                    //client.setServer(mqtt_server[0], 1883);
                                                    client.setCallback(callback);
                                                  }
#endif
#ifdef NURSECALLING
#ifdef WEBSOCKETIO  
if (myConfig.socketio){
#ifndef RS485
                                                  if (strlen(myConfig.myServer) > 10 && strlen(myConfig.myServer) < 20 )
                                                  {
                                                    path = "/socket.io/?asccode=" + String(myConfig.asccode) + "&d=" + bed_id + "&type=1&EIO=3";
                                                    webSocketIo.begin(myConfig.myServer, myConfig.myPort, path,"");
                                                    //webSocketIo.setReconnectInterval(2000);
                                                    webSocketIo.onEvent(socketIOEvent);
#ifdef debugmode                                                            
                                                    Serial.println("Connecting to socket " + String(myConfig.myServer) + " on port " + String(myConfig.myPort));
                                                    Serial.println("Path is  " + String(path));
#endif                                                    
#pragma message "I am in nursecalling"
                                                  }
#endif
}
#endif
#endif
#ifdef NURSECALLNEW
if (!myConfig.socketio){

                                                  if (strlen(myConfig.myServer) > 10 && strlen(myConfig.myServer) < 20 && isConnected())
                                                  { 
                                                    webSocketClient.begin(myConfig.myServer, myConfig.myPort, "/","");
                                                    webSocketClient.onEvent(webSocketEventClient);
                                                    webSocketClient.setReconnectInterval(2000);
                                                    webSocketClient.enableHeartbeat(3000, 3000, 2);
#ifdef debugmode                                                            
                                                    Serial.println("Connecting to socket12 " + String(myConfig.myServer) + " on port " + String(myConfig.myPort));
                                                    //Serial.println("Path is  " + String(path));
#endif                                                    
#pragma message "I am in nursecallNew"
                                                  }
}
#endif
/*
                                                  // Initialize the NAT feature
                                                  ip_napt_init(IP_NAPT_MAX, IP_PORTMAP_MAX);
                                                  // Enable NAT on the AP interface
                                                  ip_napt_enable_no(1, 1);
                                                  // Set the DNS server for clients of the AP to the one we also use for the STA interface
                                                  dhcps_set_DNS(WiFi.dnsIP());
  */                                                
                                                  /*                                                  
                                                  if (strlen(myConfig.myServer) > 10 && strlen(myConfig.myServer) <20)
                                                  {
                                                    webSocketClient.begin(myConfig.myServer, myConfig.myPort, "/","");
                                                    webSocketClient.onEvent(webSocketEventClient);
                                                    webSocketClient.setReconnectInterval(2000);
                                                    webSocketClient.enableHeartbeat(3000, 3000, 2);

                                                  }
                                                  */
                                                }

                                                /*
    else if (WiFi.localIP().toString()=="192.168.8.66")
      webSocketClient.begin("192.168.8.123", 81, "/");
    else
      webSocketClient.begin("192.168.11.4", 81, "/");
  */
                                                // event handler

                                                // use HTTP Basic Authorization this is optional remove if not needed
                                                //webSocketClient.setAuthorization("user", "Password");

                                                // try ever 5000 again if connection has failed

                                                // start heartbeat (optional)
                                                // ping server every 15000 ms
                                                // expect pong from server within 3000 ms
                                                // consider connection disconnected if pong is not received 2 times
                                              });

  disconnectedEventHandler = WiFi.onStationModeDisconnected([](const WiFiEventStationModeDisconnected &event)
                                                            {
#ifdef debugmode                                                              
                                                              Serial.printf("Station disconnected %d SSCNT %d\r\n",disconnectcount,ssidconnected);
#endif                                                              
                                                              //webSocketClient.disconnect();
                                                              disconnectcount++;
                                                              //WiFi.reconnect();
                                                              //WiFi.disconnect(true);
                                                              ssidconnected++;
                                                              if (ssidconnected<5)
                                                              {
                                                                //delay(1000);
                                                                WiFi.reconnect();
                                                                myruntime = nowmillis+10000;
                                                                return;
                                                                //myrunmodeindex--;
                                                                //APlistClean();
                                                              }
                                                              ssidconnected = 0;
                                                              if (disconnectcount > 30)
                                                              {
                                                                disconnectcount = 0;
                                                                if (!amServer)
                                                                setup_AP(0);                                                                
                                                              }
                                                              WiFi.disconnect(true);
                                                              amServer = AmServer();
                                                              webSocketClient.setReconnectInterval(300000);
                                                              if (webSocketClient.isConnected()) webSocketClient.disconnect();
                                                              //webSocketClient.clientDisconnect()
                                                              if (webSocket.connectedClients()==0)
                                                              setup_AP(0);
#ifdef debugmode                                                              
                                                              dbgPrintln(1, "Disconnected from Wi-Fi: " + event.ssid + " because: " + String(event.reason)+" "+String(WiFi.status()));
#endif                                                              
                                                              if (event.reason==8 || event.reason==2) {
                                                                //WiFi.mode(WIFI_OFF);
                                                                //WiFi.mode(WIFI_AP_STA);
                                                              }
                                                              myruntime = nowmillis+10000;
                                                            });
}

#ifdef ALPHACHANGE
void alphaChanged(EspalexaDevice *d)
{
  if (d->getId() == 0)
    return;
  return;
}
#endif
char messg[1000];
void callback(char *topic, byte *payload, unsigned int length)
{
#ifdef debugmode  
  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("] ");
  Serial.println();
#endif  
  char *data = (char *)topic;
  if (strstr(data, "/"))
    data = strstr(data, "/") + 1;
  if (strstr(data, "/"))
    data = strstr(data, "/") + 1;
  strlcpy(messg, data, sizeof(messg));
  strlcat(messg, "=", sizeof(messg));
  uint8_t messglen = strlen(messg);
  memcpy(messg + messglen, payload, length);
  messg[messglen + length] = 0;

  //for (int i = 0; i < length; i++)
  {
    //strlcat(messg,payload[i], sizeof(messg));
    //*(messg+messglen+i)=(payload[i]);
    //Serial.print((char)payload[i]);
  }

  //strlcat(messg,(char *)payload, sizeof(messg));
#ifdef debugmode
  Serial.println(messg);
#endif  
  sendToAll(messg,2);
  decodeString2(messg, 2);
  
  
}
#ifndef MQTTNOTREQUIRED
boolean mqttconnected = 0;
uint8_t mqttserver = 0;
int value = 0;
boolean reconnect()
{
  String clientId = "EClient-";
  clientId += ID;
  const char *username = "mqtt_user_name";
  const char *password = "mqtt_password";
  mqttserver++;
  if (mqttserver > 3)
    mqttserver = 0;
  //mqtt_server[mqttserver]
  //client.setServer("www.ask4token.com", 1883);
  //sendToAll("INFOAA:connecting to "+mqtt_server[mqttserver],1);
  client.setServer(mqtt_server[mqttserver].c_str(), 1883);
  client.setCallback(callback);
  client.setBufferSize(1024);
  if (!isConnected()) return false;
  debugdata(String("trying mqttconnect "+String(wclienttimedelay)).c_str());
#ifdef debugmode    
    Serial.println("mqtt trying");
#endif    

  if (client.connect(clientId.c_str(), username, password))
  {
    mqttconnected = 1;
    // Once connected, publish an announcement...
    //client.publish(outTopic.c_str(), "hello world");
    // ... and resubscribe
#ifdef debugmode    
    Serial.println("mqtt connected");
#endif    
    debugdata("mqtt connected");
    Mysubscribe(atoi(ID.c_str()));
    connectAll();
    return true;
  }
  debugdata("mqtt not connected");

  return client.connected();
}

long lastReconnectAttempt = 0;
void mqttloop()
{
  if (amServer && isConnected())
  {
    if (!client.connected())
    {
      mqttconnected = 0;
      long now = nowmillis;
      if (now - lastReconnectAttempt > wclienttimedelay)
      {        
        lastReconnectAttempt = now;
        
        // Attempt to reconnect 
        espClient.setTimeout(1000);       
        if (reconnect())
        {
          wclienttimedelay=1000;
          lastReconnectAttempt = 0;
        }
      }
      if (wclienttimedelay<180000)
        wclienttimedelay=wclienttimedelay+5000;      
    }
    else
    {
      // Client connected

      client.loop();
      unsigned long now = nowmillis;
      if (now - lastMsg > 2000)
      {
        lastMsg = now;
        ++value;
        //snprintf(msg, MSG_BUFFER_SIZE, "Note:hello world #%ld", value);
        //Serial.print("Publish message: ");
        //Serial.println(msg);
        //client.publish(outTopic.c_str(), msg);
      }
    }
  }
}
#endif
unsigned long last_10sec = 0, dcount = 0;
unsigned int counter = 0;
uint8_t firsttime = 0;
unsigned long wifimultirun = 0;
String tdinputn(String spanstring,String nameString,String required,String nameid,int maxlength,String valuestring,int colspan)
{
          return F("<td colspan=")+String(colspan)+QUOTE(>
          <label for="field1">
          <span 
)+spanstring+">"+nameString+"<span class=required>"+required+QUOTE(</span></span> 
          <input type="text" class="input-field" id="
)+nameid+"\" name=\""+nameid+QUOTE(" value="
)+valuestring+QUOTE(" maxlength="
)+String(maxlength)+QUOTE(" />
          </label>
        </td>                                     
);
}

#define index_html_gz_len 2679
const uint8_t index_html_gz[] PROGMEM = {  
0x1F, 0x8B, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0xED, 0x1B, 0x6B, 0x6F, 0xDB, 0xC8, 
0xF1, 0xBB, 0x7E, 0xC5, 0x86, 0xBD, 0x46, 0x24, 0x64, 0x4B, 0x51, 0xEE, 0x02, 0x14, 0x96, 0xE4, 
0x22, 0x71, 0x92, 0xD6, 0xE8, 0x5D, 0x12, 0xC4, 0x6E, 0x0F, 0x85, 0x21, 0xDC, 0x51, 0xE2, 0xCA, 
0xA2, 0x4C, 0x91, 0x3A, 0x72, 0x25, 0x5F, 0x9A, 0xE8, 0xBF, 0xDF, 0xCC, 0x2E, 0x1F, 0xBB, 0xCB, 
0xE5, 0x43, 0x4A, 0x70, 0x69, 0xAF, 0x26, 0x0C, 0x4B, 0xDA, 0x9D, 0x99, 0x9D, 0xD7, 0xCE, 0xCC, 
0x0E, 0x49, 0x42, 0xE4, 0xAB, 0x33, 0x7E, 0xF4, 0xF2, 0xED, 0xC5, 0xF5, 0xBF, 0xDF, 0xBD, 0x22, 
0x4B, 0xB6, 0x0E, 0xCE, 0x3B, 0xE3, 0xF4, 0x63, 0x16, 0x79, 0x1F, 0xE0, 0x63, 0x43, 0x7C, 0x6F, 
0x62, 0x79, 0x74, 0x1D, 0x59, 0xE7, 0xE3, 0xC1, 0x06, 0x46, 0x3C, 0x7F, 0x87, 0x63, 0xC9, 0xD2, 
0x8D, 0xE9, 0xF9, 0x15, 0xFE, 0x1F, 0x0F, 0x60, 0x0C, 0x66, 0x92, 0x79, 0xEC, 0x6F, 0xD8, 0x79, 
0xA7, 0x83, 0x84, 0x03, 0xCA, 0x48, 0x12, 0xCD, 0xEF, 0xE0, 0x63, 0x42, 0x42, 0x7A, 0x4F, 0x7E, 
0xA4, 0xB3, 0x2B, 0xFE, 0xDB, 0xB6, 0xEE, 0x93, 0xB3, 0xC1, 0xC0, 0xEA, 0x05, 0xD1, 0xDC, 0x65, 
0x7E, 0x14, 0xF6, 0x97, 0x51, 0xC2, 0x7A, 0xD6, 0xD9, 0x5F, 0x86, 0x96, 0x33, 0x12, 0xD8, 0x3B, 
0x37, 0xC6, 0x45, 0xEE, 0xFD, 0xD0, 0x8B, 0xEE, 0xFB, 0x05, 0x60, 0x4C, 0x17, 0xFD, 0x64, 0x13, 
0xF8, 0x40, 0xE4, 0xAF, 0x96, 0x73, 0x33, 0x9C, 0x8E, 0x38, 0xB8, 0x40, 0x12, 0xCB, 0xF5, 0xA3, 
0x30, 0xDA, 0xD0, 0x10, 0x56, 0x5D, 0x6C, 0xC3, 0x39, 0xA2, 0x11, 0x9B, 0x3A, 0xE4, 0x63, 0x27, 
0x17, 0x19, 0xFF, 0xED, 0x47, 0x1A, 0xCE, 0x9A, 0x26, 0x89, 0x7B, 0x4B, 0x55, 0xB4, 0x1D, 0x0D, 
0x59, 0x09, 0x35, 0xE3, 0x2F, 0x61, 0x31, 0x40, 0x73, 0x98, 0xBE, 0xE7, 0x32, 0x77, 0x94, 0xCF, 
0xFA, 0x0B, 0x62, 0xC3, 0x6C, 0x3F, 0x61, 0x6E, 0xCC, 0x92, 0x1F, 0x7D, 0xB6, 0xB4, 0xAD, 0x8B, 
0x28, 0x0C, 0xE9, 0x9C, 0x51, 0xCF, 0x72, 0x9C, 0x1C, 0xB0, 0xA0, 0x8C, 0xD7, 0x3C, 0x0A, 0x13, 
0x46, 0x7C, 0x46, 0xD7, 0x09, 0x10, 0xE6, 0x04, 0x84, 0xA8, 0x67, 0xA0, 0x97, 0x12, 0x0B, 0xD9, 
0x42, 0xA0, 0xA6, 0xC9, 0x36, 0xF4, 0xE8, 0xC2, 0x0F, 0xA9, 0xE7, 0x68, 0x24, 0x53, 0x10, 0x24, 
0x79, 0xF3, 0x74, 0xEA, 0x68, 0x73, 0x04, 0x75, 0x2C, 0x16, 0x04, 0x55, 0xF6, 0xAC, 0x89, 0x35, 
0xD2, 0x20, 0x68, 0x90, 0x50, 0x13, 0x92, 0xA5, 0x41, 0xEE, 0x95, 0x5F, 0xA9, 0x52, 0x13, 0x1A, 
0x7A, 0xC0, 0x5E, 0xCF, 0xBA, 0xA6, 0x09, 0x43, 0xD3, 0x96, 0xA1, 0x4B, 0xF4, 0x0D, 0xAA, 0x43, 
0x0A, 0xAF, 0xDF, 0xBE, 0xFF, 0x01, 0x14, 0x57, 0x92, 0x0E, 0x55, 0x16, 0x05, 0x14, 0x3C, 0xE4, 
0xD6, 0xB6, 0x5E, 0x47, 0xF1, 0x9A, 0x2C, 0x22, 0x50, 0x06, 0xB1, 0x7A, 0x40, 0xC4, 0xD1, 0xA5, 
0x21, 0xA8, 0xD4, 0x09, 0x27, 0xBF, 0x9D, 0xC1, 0x87, 0x1F, 0xDE, 0x02, 0xF5, 0x7E, 0x40, 0xC3, 
0x5B, 0xB6, 0xEC, 0x3D, 0x33, 0xC0, 0x2B, 0xF4, 0xD1, 0xE0, 0x7E, 0x52, 0x4D, 0x7B, 0x19, 0xDD, 
0xC3, 0x8C, 0x5D, 0x9E, 0x55, 0xB5, 0x63, 0xD6, 0xA9, 0x59, 0x6E, 0xA1, 0xB9, 0xB2, 0xDC, 0x65, 
0xEE, 0xC4, 0xAA, 0x25, 0xB0, 0xE3, 0x97, 0x7E, 0xFF, 0xEA, 0xEA, 0xDD, 0xDB, 0x37, 0x57, 0xAF, 
0x0E, 0x59, 0xDE, 0x04, 0xD5, 0x6E, 0xF0, 0x78, 0x3E, 0xAF, 0x2C, 0x87, 0x7C, 0xFA, 0x44, 0xF4, 
0xFD, 0x76, 0x55, 0xCD, 0xF7, 0x60, 0xE0, 0x06, 0x34, 0x66, 0xBF, 0x07, 0xCF, 0xD9, 0x52, 0x37, 
0x69, 0x78, 0x99, 0x92, 0x97, 0x10, 0x29, 0x48, 0x4C, 0xE7, 0xD4, 0xDF, 0x51, 0x8F, 0x2C, 0xE2, 
0x68, 0x4D, 0x12, 0x1A, 0xEF, 0x68, 0x7C, 0x46, 0xBE, 0xF9, 0x58, 0x04, 0x93, 0xBD, 0x81, 0x33, 
0x2F, 0x9A, 0x6F, 0xD7, 0x08, 0x70, 0x4B, 0xD9, 0xAB, 0x80, 0xE2, 0xD7, 0x17, 0x1F, 0x2E, 0x3D, 
0xDB, 0x0A, 0xDC, 0x19, 0x0D, 0x18, 0xFD, 0x95, 0xA1, 0x0B, 0x5A, 0x4E, 0xDF, 0x87, 0x50, 0x13, 
0xFF, 0xFD, 0xFA, 0x87, 0xEF, 0x27, 0xDD, 0xF1, 0x2C, 0x3E, 0xEF, 0xF6, 0x0A, 0xBA, 0x3D, 0x31, 
0x32, 0x32, 0x07, 0xC1, 0x79, 0x10, 0x25, 0x0D, 0x21, 0x10, 0xAD, 0x20, 0xC8, 0xDD, 0xBB, 0xC9, 
0x45, 0x40, 0xDD, 0x50, 0x57, 0xB3, 0x90, 0xF8, 0xE7, 0x1B, 0x4E, 0x6C, 0x4A, 0xD2, 0xC0, 0x87, 
0xD4, 0xF8, 0x88, 0x07, 0x1F, 0x80, 0x15, 0x7C, 0x38, 0x01, 0x07, 0xF2, 0xE8, 0x24, 0x93, 0x1A, 
0x7F, 0xEC, 0x41, 0x33, 0x6E, 0x12, 0x85, 0xF9, 0xA0, 0xF8, 0xB9, 0xFF, 0x59, 0x0E, 0x1E, 0x5C, 
0xD3, 0xC6, 0x35, 0xBB, 0x86, 0x35, 0x3D, 0x9F, 0x7A, 0xDD, 0x52, 0xEC, 0x29, 0x49, 0x4E, 0xE3, 
0x38, 0x8A, 0x55, 0xC9, 0x71, 0x44, 0x96, 0x2D, 0x93, 0x8B, 0x4F, 0x4C, 0xD1, 0x5A, 0xF8, 0xA5, 
0x9F, 0x5A, 0x36, 0xE7, 0x11, 0x49, 0xE7, 0x39, 0x6C, 0x01, 0x21, 0x29, 0x8C, 0x26, 0xA7, 0xC3, 
0x91, 0x32, 0xF4, 0x62, 0xCB, 0x18, 0x48, 0x69, 0xCD, 0xF8, 0x27, 0xC4, 0x52, 0x9E, 0x2D, 0x79, 
0x3E, 0xC1, 0xC8, 0xCA, 0x61, 0x73, 0x4E, 0xC0, 0x3D, 0x7C, 0x37, 0xF0, 0xFF, 0x43, 0x6D, 0x44, 
0x95, 0x39, 0xE2, 0xE4, 0x7C, 0x1A, 0x78, 0x27, 0x04, 0x33, 0xC6, 0xCD, 0x74, 0xA4, 0x4C, 0x05, 
0x6E, 0xC2, 0x42, 0x77, 0x4D, 0x95, 0x68, 0x9D, 0x4D, 0x40, 0x10, 0xCF, 0xB8, 0x92, 0x87, 0xE7, 
0x21, 0x9B, 0x3C, 0x51, 0x33, 0x19, 0xFB, 0xB0, 0xA1, 0xD1, 0x82, 0xF3, 0x4D, 0x26, 0x13, 0xD2, 
0x8D, 0x66, 0x2B, 0xD0, 0x6D, 0x97, 0x3C, 0x7E, 0xCC, 0xC7, 0xFA, 0x21, 0x18, 0xEE, 0x0D, 0x2C, 
0xD3, 0x67, 0xD1, 0xF7, 0xD1, 0x3D, 0x8D, 0x2F, 0xDC, 0x84, 0xDA, 0x0E, 0x82, 0x5A, 0x38, 0x6F, 
0xE9, 0xFE, 0xC1, 0x97, 0x12, 0x09, 0x1A, 0xD1, 0xA9, 0xF0, 0xE4, 0x24, 0x0D, 0xC3, 0xAA, 0xDB, 
0x03, 0x04, 0xA4, 0x2F, 0x00, 0x7D, 0x32, 0x22, 0x3E, 0x19, 0x23, 0x1E, 0x7C, 0xE9, 0xF5, 0x4C, 
0x5B, 0x9B, 0x6B, 0x42, 0xA7, 0x7A, 0xE3, 0x4F, 0xCB, 0x1B, 0x09, 0xA5, 0xE2, 0xD0, 0x7D, 0x54, 
0x0F, 0x0A, 0xF2, 0x48, 0xFC, 0xF4, 0xFC, 0xC4, 0x9D, 0x05, 0xE0, 0xA2, 0x28, 0x1B, 0x1F, 0x41, 
0xE1, 0xC9, 0x23, 0x90, 0x7A, 0xE1, 0x07, 0xB4, 0x6B, 0x18, 0x8F, 0x69, 0x42, 0x99, 0x69, 0x02, 
0x52, 0xCC, 0xDA, 0x37, 0xCE, 0x08, 0xAB, 0x77, 0xDB, 0x84, 0x55, 0x0B, 0x2B, 0x27, 0x21, 0x18, 
0xCF, 0x3C, 0x05, 0xD7, 0x15, 0x91, 0x4B, 0x41, 0x96, 0x30, 0x49, 0x2F, 0xE5, 0xC2, 0xF7, 0x4C, 
0x69, 0xA2, 0xAC, 0x95, 0x47, 0x93, 0xCC, 0x7D, 0x80, 0xCF, 0xC2, 0x33, 0x84, 0xEB, 0xF4, 0x7A, 
0xA3, 0xDC, 0xB9, 0x0A, 0x94, 0x91, 0xB2, 0x38, 0x02, 0x10, 0x3F, 0x9C, 0xC7, 0xDC, 0x10, 0xA0, 
0x53, 0x16, 0x81, 0x00, 0x02, 0xDF, 0xD9, 0x37, 0x70, 0xC0, 0x75, 0x85, 0xCE, 0x96, 0x80, 0x21, 
0xE7, 0xEC, 0x74, 0xBD, 0x0D, 0x98, 0xBF, 0x01, 0x0B, 0x54, 0x29, 0x2D, 0x77, 0x96, 0x95, 0xC1, 
0x03, 0xFA, 0xD1, 0x06, 0x77, 0x52, 0xE6, 0x62, 0xE4, 0x94, 0x0C, 0x47, 0x64, 0x45, 0xCE, 0xB9, 
0x5B, 0xAD, 0x4E, 0x4F, 0xEB, 0x88, 0xAA, 0x7C, 0xA5, 0x84, 0x6E, 0x56, 0xD3, 0xBE, 0xE0, 0x0C, 
0x4A, 0xAE, 0x5A, 0xD4, 0x7A, 0xC2, 0x78, 0xF1, 0x4D, 0xCC, 0x35, 0x99, 0x5B, 0xC8, 0x6C, 0x5A, 
0x45, 0x54, 0x8E, 0xB0, 0x71, 0xE3, 0x84, 0x5E, 0x86, 0xCC, 0xE6, 0x3F, 0xD3, 0xA2, 0xC6, 0x7E, 
0xE6, 0x54, 0xF8, 0x86, 0x7C, 0x25, 0x37, 0xC2, 0x12, 0x53, 0x54, 0x17, 0xDF, 0x05, 0x3D, 0x62, 
0x7D, 0x42, 0x37, 0xA1, 0x21, 0x46, 0xE2, 0x7F, 0xBE, 0xBF, 0xBC, 0x88, 0xD6, 0x1B, 0x08, 0x8C, 
0x48, 0x5E, 0x97, 0x7D, 0xE7, 0x06, 0xDB, 0x2A, 0x0F, 0xCC, 0x2E, 0xB3, 0x89, 0xAB, 0x67, 0xD2, 
0xB8, 0x8E, 0xBA, 0xB6, 0xB5, 0x0D, 0x33, 0x5F, 0xD2, 0xF9, 0xDD, 0x2C, 0xFA, 0xD5, 0xB8, 0xFF, 
0x5C, 0xCF, 0x8F, 0xBA, 0x95, 0xB9, 0x1E, 0xAF, 0x5C, 0xC3, 0xA4, 0x8D, 0x8A, 0x33, 0xC8, 0x23, 
0x94, 0x7B, 0x84, 0x52, 0xEB, 0x34, 0x29, 0x69, 0x44, 0x00, 0x73, 0x3D, 0x98, 0x8A, 0xFC, 0xAF, 
0x20, 0xAB, 0xBA, 0x57, 0x27, 0xB2, 0x95, 0xAA, 0x77, 0x44, 0xFD, 0x6E, 0xC8, 0xA2, 0x4C, 0xF6, 
0xA5, 0x27, 0xF1, 0xD5, 0xA8, 0xAC, 0xEC, 0x92, 0x63, 0x50, 0x4A, 0xA7, 0x79, 0x3B, 0x1C, 0x64, 
0xB8, 0x66, 0xAA, 0xD5, 0xAE, 0x6F, 0x2C, 0x12, 0x3F, 0x87, 0x99, 0x16, 0x5E, 0xD4, 0x50, 0xB7, 
0x16, 0xBF, 0x8A, 0x6F, 0x31, 0x65, 0xDB, 0x18, 0x2A, 0x8F, 0xFE, 0x2A, 0xF2, 0x43, 0xBB, 0x4B, 
0xBA, 0x0E, 0x54, 0x62, 0x9B, 0xC0, 0x9D, 0x53, 0x7B, 0xF0, 0xE7, 0xA7, 0x4F, 0x06, 0xB7, 0x27, 
0xA4, 0xDB, 0xCB, 0xAA, 0xAA, 0x7D, 0xA7, 0x53, 0xD4, 0x2A, 0xD2, 0x19, 0xA8, 0xF3, 0xB1, 0xD3, 
0x29, 0x1F, 0x11, 0xA4, 0x43, 0xEE, 0x9D, 0x7A, 0xCA, 0xFD, 0xC6, 0x92, 0x33, 0x13, 0x3A, 0x32, 
0xB6, 0x1A, 0x26, 0x95, 0x65, 0x6F, 0x97, 0xB7, 0x20, 0xE4, 0xDA, 0x0E, 0x52, 0x4D, 0xB4, 0xA3, 
0xCF, 0x83, 0xE0, 0x62, 0xE9, 0x07, 0xDE, 0x1B, 0xD0, 0x55, 0x62, 0x03, 0x0D, 0x09, 0x42, 0x2D, 
0x9D, 0x78, 0x45, 0x53, 0xD0, 0x87, 0x54, 0xE5, 0x32, 0x9A, 0x2E, 0x61, 0x77, 0x71, 0x5A, 0xA6, 
0xCE, 0xB3, 0x0A, 0x24, 0xFB, 0xE7, 0x0C, 0x4E, 0x8E, 0x90, 0xC3, 0xA9, 0xDD, 0x75, 0xB9, 0xD4, 
0x5D, 0xD0, 0x06, 0xE7, 0x25, 0xEE, 0x6F, 0x96, 0x9B, 0x06, 0x94, 0x35, 0x65, 0xCB, 0xC8, 0x43, 
0x94, 0xBF, 0xBD, 0xBA, 0x6E, 0x80, 0xF5, 0x39, 0x1C, 0x4E, 0x0C, 0xBB, 0x26, 0x21, 0x14, 0x69, 
0xDC, 0xCD, 0xA6, 0x4E, 0x1A, 0xD0, 0x83, 0x4C, 0x03, 0xA1, 0xFB, 0xF0, 0x0F, 0x8E, 0xE8, 0x5C, 
0x59, 0xB6, 0x86, 0x77, 0x0D, 0xA7, 0x09, 0x54, 0xA0, 0xDD, 0xBD, 0x72, 0x77, 0x94, 0x5C, 0x2F, 
0xFD, 0xA4, 0xEB, 0xE8, 0xF8, 0x2A, 0xB7, 0x73, 0x70, 0xDB, 0x04, 0x19, 0xC6, 0xB9, 0x6C, 0xAD, 
0x8E, 0xCA, 0x70, 0xDA, 0xAD, 0xE1, 0x99, 0xFA, 0x2E, 0x16, 0x75, 0x1D, 0x7C, 0x8E, 0x53, 0x87, 
0xC8, 0x6A, 0x40, 0x18, 0x2B, 0x6A, 0x3C, 0xD9, 0x87, 0xEE, 0xB2, 0x13, 0x9B, 0x3C, 0xA8, 0xE0, 
0xA6, 0x2E, 0xA6, 0xCE, 0xDD, 0xDC, 0xC5, 0x53, 0x8E, 0x28, 0xBC, 0x6F, 0x13, 0x47, 0x1B, 0xA8, 
0xE5, 0x7D, 0x8A, 0x55, 0x73, 0x01, 0x91, 0x39, 0xE2, 0xA7, 0xAC, 0x57, 0xE1, 0x4F, 0xEE, 0xE2, 
0xF4, 0xDB, 0x82, 0x97, 0xA1, 0xC0, 0x2F, 0xA6, 0xA0, 0x02, 0x3F, 0xAB, 0x28, 0x60, 0x66, 0x28, 
0x87, 0x65, 0x51, 0xF7, 0x63, 0x64, 0xCD, 0x41, 0x6F, 0x9E, 0x4C, 0x55, 0x63, 0x8B, 0x43, 0x40, 
0x35, 0x0C, 0xF0, 0xCA, 0xFC, 0x70, 0x4B, 0xB3, 0x91, 0x6C, 0x7B, 0xE6, 0xBC, 0x0C, 0xDB, 0xF3, 
0x72, 0xF8, 0x5A, 0xFA, 0x62, 0x4F, 0xDB, 0x2D, 0xC6, 0x7C, 0x16, 0xD0, 0x23, 0xD6, 0x51, 0x4A, 
0xC7, 0x4B, 0xE2, 0xAE, 0xC9, 0x92, 0xC6, 0xB4, 0x68, 0x1A, 0x21, 0x1F, 0xE5, 0xD5, 0xC7, 0xE4, 
0x99, 0x53, 0xD0, 0xE4, 0x8E, 0xA6, 0x9C, 0xB3, 0x2E, 0xC1, 0xB6, 0xC0, 0x4C, 0xC1, 0x1E, 0x3F, 
0x29, 0x9F, 0xC9, 0xDC, 0x0D, 0xA7, 0x27, 0xF9, 0x2C, 0x8F, 0x70, 0xCB, 0x28, 0xF0, 0xF0, 0x34, 
0x5E, 0x01, 0x13, 0xD3, 0x5F, 0xB6, 0x7E, 0x4C, 0x3D, 0x05, 0xE0, 0xBB, 0x29, 0x3F, 0xEE, 0x0C, 
0xAD, 0x02, 0xEE, 0x8E, 0x7E, 0x38, 0x23, 0x16, 0x3A, 0xD7, 0x4F, 0x56, 0xCF, 0xF6, 0x4F, 0xBF, 
0x75, 0x4E, 0x3A, 0xD9, 0xF9, 0xB0, 0xD8, 0x0A, 0xAA, 0x58, 0xA0, 0x2A, 0x4E, 0xE7, 0xDA, 0xC2, 
0x8E, 0x46, 0x79, 0xFC, 0xD2, 0xD2, 0xED, 0x8A, 0x02, 0xA6, 0xC5, 0x32, 0x4C, 0x87, 0x9B, 0x2D, 
0x93, 0x8E, 0x7A, 0x1A, 0xF1, 0x6F, 0xA7, 0x58, 0x30, 0x59, 0x40, 0x23, 0xC7, 0xE4, 0x79, 0x03, 
0x83, 0x06, 0x4D, 0x13, 0x8B, 0x0A, 0x2F, 0xED, 0x77, 0xDE, 0x90, 0x45, 0xFA, 0xC3, 0x9A, 0x18, 
0xC3, 0x01, 0xE4, 0x28, 0x23, 0x30, 0xB4, 0x38, 0x81, 0xEC, 0x42, 0x98, 0x50, 0xD8, 0x6F, 0xC2, 
0x91, 0x2C, 0x23, 0xA3, 0x4A, 0xC3, 0x4D, 0x14, 0x32, 0xBB, 0xC9, 0xE8, 0xD9, 0x58, 0x13, 0x2E, 
0x26, 0x61, 0x19, 0x0F, 0x6C, 0xDB, 0x84, 0xE2, 0x7B, 0x1A, 0x02, 0x69, 0xC2, 0xE0, 0xB6, 0x90, 
0x91, 0xD2, 0xA4, 0x9E, 0x21, 0x69, 0x47, 0x75, 0xF0, 0xE3, 0x1A, 0x4B, 0xF0, 0x79, 0xD9, 0x12, 
0x7C, 0xA0, 0x8F, 0xBD, 0xFD, 0xD7, 0xA2, 0xCF, 0x21, 0xB1, 0xA6, 0x43, 0xE5, 0xED, 0x23, 0x19, 
0x4E, 0x52, 0x35, 0xD6, 0x23, 0xD8, 0x45, 0xB2, 0xD4, 0x78, 0xA6, 0xA4, 0x13, 0x4E, 0x49, 0xCE, 
0xE7, 0x25, 0x08, 0xA1, 0x04, 0xCD, 0xC5, 0x7E, 0x37, 0xB9, 0x5A, 0x0B, 0x40, 0xB4, 0x2B, 0xDD, 
0xC4, 0x45, 0x69, 0x5E, 0xDE, 0xA6, 0xEF, 0xEA, 0xB7, 0xE9, 0x3B, 0x48, 0x93, 0xF7, 0x51, 0xEC, 
0x7D, 0xE1, 0x9D, 0xFA, 0xB0, 0x55, 0xBF, 0xD4, 0x56, 0x3D, 0x76, 0xA7, 0xFE, 0x6F, 0xEE, 0xD0, 
0x3F, 0xCA, 0x06, 0x6D, 0xB1, 0x31, 0xDF, 0x63, 0x5E, 0x2D, 0xB2, 0x7D, 0x69, 0xFE, 0xA2, 0x61, 
0xFE, 0xA5, 0xA5, 0x77, 0xC2, 0x4D, 0x6B, 0xE8, 0xC7, 0xF3, 0x52, 0x00, 0xE0, 0x2D, 0x0B, 0xED, 
0x06, 0x5A, 0x69, 0xA3, 0xE7, 0x47, 0xDF, 0xAA, 0x1D, 0xAF, 0xC5, 0x26, 0xBE, 0xEB, 0xD3, 0x5B, 
0x87, 0xD8, 0x08, 0x2E, 0x4D, 0xC2, 0x59, 0x65, 0xEB, 0x06, 0x97, 0x29, 0x88, 0x44, 0xEB, 0x69, 
0x5E, 0xF8, 0xFE, 0xC9, 0x72, 0x4A, 0x5C, 0x89, 0x8E, 0x1A, 0xF6, 0xC9, 0xA0, 0xDA, 0x92, 0x68, 
0xE4, 0xA5, 0xFA, 0xCA, 0xDC, 0x8D, 0xC5, 0x25, 0xD3, 0x8E, 0xD1, 0xBF, 0x52, 0x91, 0x24, 0x6C, 
0xDE, 0x40, 0x2B, 0x6E, 0x6E, 0x1A, 0xB1, 0x01, 0x6E, 0xA3, 0x14, 0x6F, 0xF2, 0x95, 0x16, 0x72, 
0x85, 0x72, 0xE4, 0xB5, 0xC0, 0x16, 0xE5, 0x1E, 0xC4, 0xDE, 0xD0, 0xF6, 0x34, 0x9B, 0xF0, 0xA2, 
0x64, 0x42, 0x19, 0x5E, 0xB3, 0xD4, 0x39, 0x79, 0x52, 0xDD, 0xEF, 0x40, 0x11, 0x72, 0x8B, 0xEA, 
0x98, 0x8F, 0x89, 0x3D, 0x24, 0xE3, 0x31, 0x59, 0x39, 0x0E, 0x52, 0x31, 0x9F, 0xDE, 0x0D, 0xF7, 
0x3A, 0x74, 0x86, 0x14, 0xC9, 0x87, 0x59, 0x25, 0x5A, 0xDF, 0x96, 0x54, 0x18, 0x63, 0x71, 0x51, 
0x90, 0x9B, 0x39, 0x68, 0x4F, 0x6B, 0xE1, 0x02, 0x78, 0xEB, 0x46, 0x44, 0xFD, 0x66, 0xAD, 0xB2, 
0x82, 0xB2, 0xA0, 0x61, 0x9F, 0x68, 0x0A, 0x31, 0x75, 0xB1, 0x8C, 0x37, 0x91, 0x8C, 0xF4, 0xAB, 
0xC9, 0x1A, 0xA8, 0x1A, 0xFD, 0xF8, 0xF0, 0x5C, 0x9C, 0x5D, 0xC7, 0xE4, 0xE4, 0x5A, 0xDC, 0x83, 
0x72, 0x73, 0x2D, 0xA5, 0x96, 0x39, 0xBA, 0x96, 0x46, 0x7D, 0xAE, 0xAE, 0x45, 0x2D, 0x97, 0xD7, 
0x90, 0xF1, 0x7E, 0xC2, 0x1E, 0xD9, 0xCA, 0x44, 0x02, 0xEF, 0x62, 0x49, 0x46, 0x9D, 0xE8, 0xA9, 
0x9B, 0x7C, 0x34, 0xDF, 0xF2, 0x4D, 0xD7, 0x4E, 0xFB, 0xAE, 0xD9, 0x56, 0x69, 0xBA, 0x13, 0x9C, 
0x2D, 0xB9, 0xE2, 0x0D, 0x83, 0x4A, 0xE2, 0x47, 0xA5, 0x53, 0xF9, 0x6A, 0x97, 0x5A, 0xCB, 0x18, 
0x47, 0x54, 0x0F, 0xF2, 0xD5, 0xBA, 0x54, 0xDE, 0x97, 0x03, 0xEE, 0x67, 0xC9, 0x7C, 0x98, 0xBC, 
0x65, 0x59, 0xB9, 0x0B, 0x88, 0xD5, 0xAB, 0x25, 0x14, 0x68, 0x79, 0x68, 0xCC, 0xBD, 0xA6, 0xD2, 
0x31, 0xDB, 0x80, 0x36, 0xD7, 0x56, 0x8D, 0xCA, 0x55, 0x20, 0x25, 0xCD, 0x16, 0xAE, 0xD7, 0x36, 
0x99, 0x95, 0xEA, 0x91, 0x8B, 0xB4, 0x71, 0xFF, 0x50, 0x92, 0xFC, 0x17, 0x94, 0x24, 0xA5, 0x01, 
0xFD, 0x11, 0x27, 0xD4, 0x28, 0x11, 0x26, 0xB1, 0x7A, 0x95, 0x47, 0x90, 0xEC, 0xFA, 0xBC, 0x0A, 
0xA4, 0x9E, 0x19, 0xAE, 0x0D, 0x4E, 0x09, 0x02, 0x6F, 0xB1, 0x50, 0x85, 0xEE, 0x1E, 0xD2, 0xE0, 
0x57, 0x4F, 0x83, 0x6A, 0xC0, 0x1A, 0x8E, 0xC7, 0xAB, 0xC6, 0x5C, 0x59, 0x99, 0xBD, 0x14, 0x4F, 
0xE0, 0x3E, 0x99, 0x66, 0x49, 0xFE, 0xA8, 0x41, 0x93, 0x5B, 0x4A, 0xEC, 0xE8, 0xC9, 0xB5, 0x21, 
0x97, 0xFE, 0xBF, 0xA6, 0xD2, 0x46, 0xD4, 0xCA, 0x94, 0xF2, 0x47, 0xCA, 0xB9, 0x47, 0xE6, 0xCB, 
0x12, 0xEA, 0xBE, 0xD3, 0x3E, 0x83, 0xBE, 0x6C, 0xCE, 0xA0, 0x57, 0xFC, 0x59, 0x90, 0xA6, 0xFC, 
0xD9, 0xDC, 0x65, 0xC7, 0x4B, 0xCF, 0x9A, 0xA5, 0xB9, 0xA6, 0x38, 0x2A, 0x1E, 0x4C, 0xD1, 0x8D, 
0x79, 0x6C, 0x10, 0xFD, 0x32, 0x01, 0xF4, 0x73, 0x83, 0xE7, 0x91, 0x81, 0xB3, 0x7D, 0x6B, 0xFE, 
0xA1, 0x36, 0xD1, 0xAE, 0x87, 0x76, 0x49, 0x15, 0x63, 0x0F, 0xED, 0x92, 0x1A, 0xFA, 0x9F, 0xD7, 
0x2E, 0xA9, 0xD9, 0x16, 0xD5, 0x01, 0xCF, 0x12, 0x00, 0xA6, 0x7D, 0x21, 0x66, 0x5A, 0x65, 0x96, 
0x14, 0x14, 0x9F, 0xA2, 0x56, 0xD2, 0xD6, 0x71, 0xDD, 0x84, 0x94, 0x5A, 0xF6, 0x8C, 0x60, 0x5D, 
0x71, 0x23, 0x42, 0x94, 0x9C, 0xC2, 0x04, 0x72, 0xD9, 0x23, 0x0F, 0x1C, 0xD8, 0x97, 0x62, 0xDA, 
0x51, 0x55, 0x40, 0xFB, 0x0A, 0xE0, 0xD0, 0x92, 0xA8, 0x92, 0xF3, 0x56, 0x65, 0x51, 0xBB, 0x02, 
0xE8, 0xEB, 0xEB, 0xC0, 0x54, 0xF4, 0x54, 0x57, 0x2D, 0x5A, 0x55, 0x92, 0x3E, 0x30, 0x93, 0xFF, 
0xC3, 0x51, 0xFC, 0xC3, 0xFA, 0xA5, 0x93, 0x89, 0x24, 0x9E, 0x34, 0x6E, 0x7B, 0xB2, 0x12, 0xD0, 
0xE6, 0x42, 0x20, 0x7B, 0x68, 0xB9, 0x06, 0xD4, 0x12, 0x07, 0xBE, 0x13, 0xE9, 0xB1, 0x92, 0x3A, 
0xC2, 0xE2, 0x11, 0xA6, 0xC4, 0xDD, 0xD1, 0xEC, 0xA9, 0xE7, 0x51, 0xCE, 0xF7, 0x2C, 0x7B, 0x28, 
0xA5, 0x8A, 0x6F, 0x15, 0x45, 0xFC, 0x2A, 0xF9, 0x97, 0xE0, 0x41, 0x01, 0xC1, 0x17, 0x19, 0xFC, 
0xF9, 0x9D, 0xF2, 0x38, 0xBF, 0x1C, 0x1D, 0xF5, 0xF7, 0x93, 0xB2, 0x57, 0x5D, 0xCE, 0xC4, 0x81, 
0x3A, 0x8C, 0x7A, 0xD6, 0xA7, 0xE2, 0x2B, 0xBE, 0xF0, 0x93, 0x3F, 0x82, 0x5F, 0xF9, 0x0E, 0x06, 
0x7F, 0x4A, 0xCB, 0x72, 0x20, 0x7A, 0x66, 0x4F, 0xCF, 0x49, 0xB1, 0x7D, 0x3F, 0xCA, 0x2D, 0x58, 
0x32, 0xFD, 0x4C, 0xD6, 0xE1, 0xC1, 0x1E, 0xDA, 0xEC, 0x99, 0x02, 0xC2, 0x64, 0x15, 0xE5, 0xB5, 
0x11, 0x95, 0x60, 0x95, 0x03, 0xD7, 0x97, 0xDB, 0x85, 0x51, 0x87, 0x87, 0x19, 0x75, 0xA8, 0x2C, 
0xD8, 0x7D, 0xF1, 0xFC, 0xE2, 0x1F, 0xE9, 0x2B, 0x2A, 0x0A, 0xD0, 0xA1, 0x76, 0x4D, 0xDF, 0x3B, 
0x33, 0x1A, 0xA4, 0xCE, 0x18, 0xC3, 0x4C, 0x20, 0xCF, 0xDF, 0x29, 0xD3, 0xFC, 0x05, 0x8C, 0x51, 
0x67, 0xAF, 0xBD, 0xA1, 0x61, 0x7A, 0xEE, 0x10, 0x12, 0xAD, 0xF6, 0xE6, 0xCC, 0x3D, 0x4C, 0x52, 
0x92, 0x4E, 0xF4, 0x17, 0x7E, 0x9C, 0x30, 0x0E, 0xAF, 0xE7, 0xED, 0x14, 0x40, 0x10, 0x15, 0xEB, 
0x96, 0x71, 0x8A, 0x78, 0xB2, 0xEF, 0x14, 0xFF, 0xA5, 0x77, 0x46, 0x42, 0x8F, 0x81, 0xF4, 0xC7, 
0xAB, 0x67, 0x3C, 0xC8, 0x5E, 0xE7, 0x1C, 0xF3, 0xF0, 0x41, 0xF8, 0x63, 0xBE, 0xE9, 0x96, 0xE5, 
0x31, 0x60, 0x32, 0x73, 0xC1, 0x16, 0xA9, 0x4D, 0x26, 0xD6, 0xCA, 0xDD, 0xB9, 0x02, 0xE5, 0xAC, 
0x58, 0xDD, 0x02, 0xF4, 0x41, 0xFA, 0x2A, 0xE9, 0x40, 0xBC, 0x59, 0x8A, 0xF4, 0x7F, 0x03, 0x42, 
0x2F, 0x85, 0xE2, 0x84, 0x3A, 0x00, 0x00
};


void ethernetconnection() {
 #ifdef ether86 
  int conn = strncmp(myConfig.mySSID, "0000", 5);
  if (conn != 0) return  ;  
  uint8_t mac[WL_MAC_ADDR_LENGTH]; 
  if (conn == 0 ) {
    WiFi.macAddress(mac);

    

    SPI.begin();
    SPI.setBitOrder(MSBFIRST);
    SPI.setDataMode(SPI_MODE0);
    SPI.setFrequency(4000000);

    
    eth.setDefault(); // use ethernet for default route

    String ipad = myConfig.myIP;
    String netm = myConfig.myNetmask;
    String gatw = myConfig.myGateway;
    //IPAddress ipipad, ipnetm, ipgatw,ipdns;
    IPAddress ipipad, ipnetm, ipgatw,ipdns,ipdns1;
    ipdns.fromString("8.8.8.8");
    ipdns1.fromString("8.8.4.4");
    if (ipipad.fromString(ipad.c_str()) == 1 && ipnetm.fromString(netm.c_str()) == 1 && ipgatw.fromString(gatw.c_str()) == 1)
    {
      if (ipipad[0] > 0)
        eth.config(ipipad, ipgatw,ipnetm,ipdns,ipdns1);
    }

    eth.setDefault();
    uint8_t etmac[WL_MAC_ADDR_LENGTH]; 
    for (int i = 0; i < 6; i++)
    {
      etmac[i] = mac[i]+((i==5)?1:0);
    }
#ifdef debugmode                                                            
        Serial.println("starging eth ");
#endif                                                    
    
    if (!eth.begin(etmac))
    {
        ethercon=0;
#ifdef debugmode                                                            
        Serial.println("no eth ");
#endif                                                    
    }
    else
    {
      
      unsigned long jmillis=millis();
      while (!eth.connected() && millis()-jmillis<30000)
      {
        
        delay(100);
        yield();
        
      }
#ifdef debugmode                                                            
        Serial.println("eth chk");
#endif                                                    

      if (millis()-jmillis>30000)
        ethercon=0;
      else
        ethercon=1;
      
      eth.setDefault();
      
    }
    //server.begin();                          

    if (ethercon==1)
    {
#ifdef debugmode                                                            
        Serial.println("eth ok");
        Serial.println(((ethercon==1)?eth.localIP().toString():WiFi.localIP().toString()));
#endif                                                    

      setup_AP(1);
      
      amServer = AmServer();


#ifndef MQTTNOTREQUIRED
      if (amServer==1){
        client.setServer("www.ask4token.com", 1883);
        client.setCallback(callback);
      }
#endif
#ifdef NURSECALLING
#ifdef WEBSOCKETIO  
if (myConfig.socketio){
#ifndef RS485
      if (strlen(myConfig.myServer) > 10 && strlen(myConfig.myServer) < 20 )
      {
        path = "/socket.io/?asccode=" + String(myConfig.asccode) + "&d=" + bed_id + "&type=1&EIO=3";
        webSocketIo.begin(myConfig.myServer, myConfig.myPort, path,"");
        //webSocketIo.setReconnectInterval(2000);
        webSocketIo.onEvent(socketIOEvent);
#ifdef debugmode                                                            
        Serial.println("Connecting to socket " + String(myConfig.myServer) + " on port " + String(myConfig.myPort));
        Serial.println("Path is  " + String(path));
#endif                                                    
#pragma message "I am in nursecalling"
      }
#endif
}
#endif
#endif
#ifdef NURSECALLNEW
      if (strlen(myConfig.myServer) > 10 && strlen(myConfig.myServer) < 20 && isConnected())
      { 
        webSocketClient.begin(myConfig.myServer, myConfig.myPort, "/","");
        webSocketClient.onEvent(webSocketEventClient);
        webSocketClient.setReconnectInterval(2000);
        webSocketClient.enableHeartbeat(3000, 3000, 2);
#ifdef debugmode                                                            
        Serial.println("Connecting to socket " + String(myConfig.myServer) + " on port " + String(myConfig.myPort));
        //Serial.println("Path is  " + String(path));
#endif                                                    
#pragma message "I am in nursecallNew"
      }
#endif


    }

  } 
#endif  
}


void startconnection()
{

  EEPROM.begin(4096);
  EEPROM.get(1000, myConfig);
  //EEPROM.get(100 + sizeof(myConfig), myConfig.schedule);

  WiFi.persistent(false);

  WiFi.mode(WIFI_AP_STA);
  WiFi.setAutoReconnect(false);
  WiFi.disconnect(true);
  WiFi.setOutputPower(20.5);
  setup_AP(0);
  connectWiFiEvents();
#ifdef ether86  
  int conn = strncmp(myConfig.mySSID, "0000", 4);
  if (conn==0) ethernetconnection();
#endif

  //WiFiMulti.addAP("test_ms", "netsol@123MS");
  //WiFi.setTimeout(5000);

  if (String(myConfig.mySSID).length() > 3 && String(myConfig.myPass).length() > 3 && ethercon==0)
    addAP(myConfig.mySSID, myConfig.myPass);


    addAP("homeauto", "HA@123home");
    addAP("test_ms10", "netsol@123MS");  
    //addAP("Avant BKG", "Avant@72");
    //addAP("test_ms10", "netsol@123MS");  
    //addAP("NETE_5G", "Nete@123#");
    //addAP("test_ms", "netsol@123MS");
  /*  
    //addAP("homeauto", "HA@123home");
    addAP("phospital", "Polaris@#$2024");
    addAP("phospital_IoT", "Polaris@#$2024");
    addAP("test_ms", "netsol@123MS");
    addAP("Controller", "Netsol@123");
  */  
    
    //addAP("test_ms", "netsol@123MS");
    /*
    addAP("NC_netsol", "Nc@123#1");
    //addAP("controller", "Netsol@123");
    addAP("Controller", "Netsol@123");
    //addAP("shailesh", "netsol@123MS");
    //addAP("Urami_", "87654321");
    //addAP("NTI78", "Shailesh12$");
    addAP("dlink-7BE1", "uqqng68399");
  */


  myrun();

  // start webSocket server
  webSocket.begin();
  //webSocket.webSocketClient.enableHeartbeat(15000, 3000, 2);enableHeartbeat(uint32_t pingInterval, uint32_t pongTimeout, uint8_t disconnectTimeoutCount)
  //webSocketClient.enableHeartbeat(3000, 3000, 2);
  webSocket.enableHeartbeat(3000, 3000, 2);
  webSocket.onEvent(webSocketEvent);
  

server.on("/forms", []()
            {
             byte  statusCode = 200;
             server.sendHeader(F("Content-Encoding"), F("gzip"));
             server.send(200, "text/html", (const char*)index_html_gz, index_html_gz_len);
            });
server.on("/debug", []()
            {
               String s ="";
               s+= "code blue alert on rooms: ";
               for(int i=0; i<Total_rooms; i++){
                if(door_state[i]>0){
                  s += String(door_state[i])+"\n";
                }
               }
               s += "active zones: \n";
               for (int i = 0; i < 8; i++) {
                    uint8_t st = pcf8574.digitalRead(i);  // read pin
                    s+= String(st)+"\n";
                  }
               //"MySetID:"+String(ID)+"\n";
                server.send(200, "text/plain", s);  
             
            });


/*
  server.on("/forms1", []()
            {
       String       content = QUOTE(
              
<!DOCTYPE html>
<html>
<body>
<p id="demo"></p>
<div id=share>Share</div>
<script>

    let socket = new WebSocket("ws://"+location.host+":81");

    var id=window.location.href.split("?")[1];
    

    socket.onopen = function (e) {
        
    };

    socket.onmessage = function (event) {
        
        var str = event.data;
        if (str.startsWith("Connected"))
        {
            const items = str.split(":");        
            if (id==undefined) {
              if (items[2])
                id= items[1]+"=";
              else
                id="";
            }
            socket.send(id+"Test");
        }
        else
            if (str.startsWith(id+"FORM")) {
              console.log("Form found "+str);
                str=str.substring(id.length+5);
                console.log("str is "+str);
                showstr(str);
            }
            else
                if (str.startsWith(id+"Test")) {
                    console.log(str);

                }
            else
                if (str.startsWith(id+"RESPONSE")) {
                    console.log(str);
                    
                    
                }
            else
                if (str.startsWith(id+"S") || str.startsWith("S")) {
                    //alert(str);
                    
                    
                }
            else
                //alert([message] Data received from server: ${event.data});
                {
                  if (document.getElementById("labeltextshow")!=null)
                  document.getElementById("labeltextshow").innerHTML='<br>'+event.data+'<br>';
                }
    };

    socket.onclose = function (event) {
        if (event.wasClean) {
            alert(`[close] Connection closed cleanly, code=${event.code} reason=${event.reason}`);
        } else {
            alert('[close] Connection died');
        }
    };

    socket.onerror = function (error) {
        alert(`[error] ${error.message}`);
    };


    var formno=-1;
    var formButton="button";
let str = "";

    function serialize(form) {
        var field, s = [];
        var lastname="";
        var lastid=-1;
        var lastcnt=0;
        if (typeof form == 'object' && form.nodeName.toLowerCase() == "form") {
            var len = form.elements.length;
            for (i = 0; i < len; i++) {
                field = form.elements[i];
                if (field.name && !field.disabled && field.type != 'file' && field.type != 'reset' && field.type != 'submit' && field.type != 'button') {
                    console.log("new field is "+field.name);
                    console.log(" field is " + field.id);

                    if (field.name!=lastname) {lastcnt=0;lastid++;lastname=field.name;console.log("last incremented to "+lastid)}
                    if (field.type == 'select-multiple') {
                        for (j = form.elements[i].options.length - 1; j >= 0; j--) {
                            if (field.options[j].selected)
                            {
                                var fname= field.id;
                                fname=parseInt(fname.substr(5));
                                s[lastid] = fname + "|" + encodeURIComponent(field.options[j].value);
                            }
                        }
                    } else if ((field.type != 'checkbox' && field.type != 'radio')) {
                        var fname = field.id;
                        fname = parseInt(fname.substr(5));
                        s[lastid] = fname + "|" + encodeURIComponent(field.value);
                    } else if (field.checked) {
                        var fname = field.id;
                        fname = parseInt(fname.substr(5));
                        if (field.type== 'checkbox')
                        {
                            lastcnt= lastcnt+ parseInt(field.value);
                            console.log(lastcnt);
                               s[lastid] = fname + "|" + encodeURIComponent(lastcnt);
                        }
                        else
                               s[lastid] = fname + "|" + encodeURIComponent(field.value);
                    }
                }
            }
        }
        return s.join(' ').replace(/%20/g, '+');
    }

function showstr(str)
{

console.log(str);
const itemsk = str.split("$");

        var div = document.getElementById('share');
        removeAllChildNodes(div);
        
        var form = document.createElement('form');
        form.setAttribute('action', 'sharer.php');
        form.setAttribute('method', 'GET');
        form.setAttribute('id', 'form1');
        
        
        var appm = document.createElement('div');
        appm.appendChild(document.createTextNode('Save This'));
        appm.setAttribute('class', 'appm');
    
    
        

    

for (kr = 0; kr < itemsk.length; kr++) {
    console.log(kr);
    console.log(itemsk.length);
console.log(itemsk[kr]);
  const properties = itemsk[kr].split("|");
    i=kr;
    if (i == 0 && properties.length == 1) {
        formno = properties[0];
        formButton = properties[0];
        continue;
      }
      if (i == 1 && properties.length == 1) {
        formButton = properties[0];
        continue;
      }

      if (i == 2 && properties.length == 1) {
        title = properties[0];
        continue;
      }

      console.log("I am here");
      if (properties.length < 5) continue;  
  
    var formItem = {
        label: properties[1],
        placeholder: properties[1],
        required: properties[4] == "1",
        key: "item_"+(i-3),

    };
    

    if (properties[0] == "T" || properties[0] == "I") {
        formItem.type = "Input";
        if (properties[3] != "") formItem.value = decodeURI(properties[3]);
        var input1 = document.createElement('input');
        input1.setAttribute('type', formItem.type);
        input1.setAttribute('placeholder', formItem.placeholder);
        input1.setAttribute('required', formItem.required);
        input1.setAttribute('name', formItem.key);
        input1.setAttribute('id', formItem.key );
        input1.setAttribute('value', formItem.value);        
        var label = document.createElement('label');
        label.htmlFor = formItem.key;
        label.innerHTML = formItem.placeholder + "<br>";
        form.appendChild(label);

        form.appendChild(input1);
        var label = document.createElement('label');
        label.htmlFor = formItem.key;
        label.innerHTML = "<br>";
        form.appendChild(label);
                

    } else if (properties[0] == "P") {
        formItem.type = "Password";
        if (properties[3] != "") formItem.value = decodeURI(properties[3]);

        var input1 = document.createElement('input');
        input1.setAttribute('type', formItem.type);
        input1.setAttribute('placeholder', formItem.placeholder);
        input1.setAttribute('required', formItem.required);
        input1.setAttribute('name', formItem.key);
        input1.setAttribute('id', formItem.key);
        input1.setAttribute('value', formItem.value);
        var label = document.createElement('label');
        label.htmlFor = formItem.key;
        label.innerHTML = formItem.placeholder + "<br>";
        form.appendChild(label);
        form.appendChild(input1);
        var label = document.createElement('label');
        label.htmlFor = formItem.key;
        label.innerHTML = "<br>";
        form.appendChild(label);
        

    } else if (properties[0] == "R" ||
        properties[0] == "C" ||
        properties[0] == "D") {
        if (properties[0] == "R") {
            formItem.type = "radio";
            formItem.value = parseInt(decodeURI(properties[3]));
            var items = [];

            var actualItems = properties[2].split("#");
            for (j = 0; j < actualItems.length; j++) {
                var optionsValue = actualItems[j].split(":");
                var temp = {
                    label: decodeURI(optionsValue[0])
                };

                if (properties[0] == "C") {
                    if (formItem.value > 0)
                        temp.value = (formItem.value & (1 << j)) > 0;
                    else {
                        if (optionsValue[1] == "1")
                            temp.value = true;
                        else
                            temp.value = false;
                    }
                } else if (properties[0] == "R") {
                    temp.value = parseInt(decodeURI(optionsValue[1]));
                } else {
                    temp.value = decodeURI(optionsValue[1]);
                }
                var input1 = document.createElement('input');
                input1.setAttribute('type', formItem.type);
                input1.setAttribute('placeholder', formItem.placeholder);
                input1.setAttribute('required', formItem.required);
                input1.setAttribute('name', formItem.key);
                input1.setAttribute('id', formItem.key + "_" + j);
                if (temp.value == formItem.value) { 
                    input1.checked = true; 
                }
                if (j == 0) { 
                    var label = document.createElement('label');
                    label.htmlFor = formItem.key;
                    label.innerHTML = formItem.placeholder + "<br>";
                    form.appendChild(label);
                }

                var label = document.createElement('label');
                label.htmlFor = formItem.key;
                label.innerHTML = temp.label + "<br>";
                label.value = temp.value;
                input1.value = temp.value;
                form.appendChild(input1);
                form.appendChild(label);

            }

        }
        if (properties[0] == "C") {
            formItem.type = "Checkbox";
            formItem.value = parseInt(decodeURI(properties[3]));
            var items = [];

            var actualItems = properties[2].split("#");
            for (j = 0; j < actualItems.length; j++) {
                var optionsValue = actualItems[j].split(":");
                var temp = {
                    label: decodeURI(optionsValue[0])
                };

                
                console.log("Foritem value "+formItem.value);
                temp.value = (formItem.value & (1 << j)) > 0;
                
                console.log("temp value" +temp.value);
                var input1 = document.createElement('input');
                input1.setAttribute('type', formItem.type);
                input1.setAttribute('placeholder', formItem.placeholder);
                input1.setAttribute('required', formItem.required);
                input1.setAttribute('name', formItem.key);
                input1.setAttribute('id', formItem.key + "_" + j);
                input1.value = 1<<j;
                if (temp.value ) { 
                    console.log("item checked" + formItem.value);
                    input1.checked = true; }
                if (j == 0) {
                    var label = document.createElement('label');
                    label.htmlFor = formItem.key;
                    label.innerHTML = formItem.placeholder + "<br>";
                    form.appendChild(label);
                }
                form.appendChild(input1);
                var label = document.createElement('label');
                label.htmlFor = formItem.key;
                label.innerHTML = temp.label + "<br>";
                label.value = temp.value;
                
                form.appendChild(label);

                
            }


        }
        if (properties[0] == "D") {
            formItem.type = "Select";
            formItem.value = decodeURI(properties[3]);
            var items = [];
            var input1 = document.createElement('select');
            input1.setAttribute('type', formItem.type);
            input1.setAttribute('placeholder', formItem.placeholder);
            input1.setAttribute('required', formItem.required);
            input1.setAttribute('name', formItem.key);
            input1.setAttribute('id', formItem.key );

            var actualItems = properties[2].split("#");
            for (j = 0; j < actualItems.length; j++) {
                var optionsValue = actualItems[j].split(":");
                var temp = {
                    label: decodeURI(optionsValue[0])
                };

                if (properties[0] == "C") {
                    if (formItem.value > 0)
                        temp.value = (formItem.value & (1 << j)) > 0;
                    else {
                        if (optionsValue[1] == "1")
                            temp.value = true;
                        else
                            temp.value = false;
                    }
                } else if (properties[0] == "R") {
                    temp.value = parseInt(decodeURI(optionsValue[1]));
                } else {
                    temp.value = decodeURI(optionsValue[1]);
                }
                
                var option = document.createElement("option");
                option.value = temp.value;
                option.text = temp.label;
                if (temp.value == formItem.value) { option.selected = true; }
                input1.appendChild(option)
                
                
                
            }
            var label = document.createElement('label');
            label.htmlFor = formItem.key;
            label.innerHTML = formItem.placeholder + "<br>";            
            form.appendChild(label);
            form.appendChild(input1);
            
            var label = document.createElement('label');
            label.htmlFor = formItem.key;
            label.innerHTML = "<br>";
            form.appendChild(label);


        }
    

    
    
    }
  
  
}



    var submit = document.createElement('input');
    submit.setAttribute('type', 'submit');
    submit.setAttribute("value", formButton);
    submit.setAttribute('id', 'savebutton');
    var button = document.createElement('button');
    button.innerHTML = formButton;
    button.onclick = function () {
        socket.send(id+"RESPONSE:"+formno+"|"+formno+" "+serialize(document.getElementById("form1"))); return false;
    };    
    form.appendChild(button);
    var label = document.createElement('label');
    label.htmlFor = formItem.key;
    label.setAttribute('id', 'labeltextshow');
    label.innerHTML = "<br>";
    form.appendChild(label);

    var button1= document.createElement('button');
    button1.innerHTML = 'BACK';
    
    button1.onclick = function () {
        socket.send(id+"Test"); return false;
    };
    form.appendChild(button1);

    div.appendChild(form);
}

    function removeAllChildNodes(parent) {
        while (parent.firstChild) {
            parent.removeChild(parent.firstChild);
        }
    }
    function sendtest() {
        socket.send(id+"Test"); return false;
    };
</script>
<input type=button value=back onclick="javascript:sendtest()">
</body>
</html>
                  

              );
             byte  statusCode = 200;
              server.send(statusCode, "text/html", content);
            });
*/
  server.on("/reboot", []()
            {
              // send index.html
              server.send(200, "text/html", "OK");
              ESP.restart();
            });
  server.on("/send", []()
            {
              // send index.html
              sendToAll(server.arg("c").c_str(),2);
              decodeString2(server.arg("c").c_str(),1);
              server.send(200, "text/html", "OK");              
            });

  // handle index

  server.on("/changen", []() {
    
  String content="";
  content+=QUOTE( <html><head>
<link rel="stylesheet" href="/styles">
</head>
<body>
        <div class="form-style-2 container">
            <div class="sub-title">Provide Information</div>
            <form name=fr1 action="/settingn" method="get">
              <table style="margin-left:0px;">    
                <tr>
)+tdinputn("","SSID ","*","ssid",20,String(myConfig.mySSID),1)
 +tdinputn("","Password ","*","pass",20,String(myConfig.myPass),1)
 +QUOTE(</tr>  
        <tr>
)+tdinputn("","DeviceName","*","ascs",20,String(myConfig.myDeviceName),1)
 +QUOTE(</tr>
         <tr>
)+tdinputn("","ID","*","ports",5,String(myConfig.machineid),1) //
 +QUOTE( </tr>
         <tr>
)+tdinputn("","MYIP","*","ips",16,String(myConfig.myIP),1)
+QUOTE(</tr> 
        <tr>                
)+tdinputn("","GATEWAY","*","gates",16,String(myConfig.myGateway),1)
+QUOTE(</tr> 
       <tr>
)+tdinputn("","NETMASK","*","netmasks",16,String(myConfig.myNetmask),1)

+QUOTE(</tr> 

                </table>
  )+QUOTE(
                <label><input type="submit" name="submit" value="Submit" /></label>
            </form>
        </div>
    </div>  


</body>
</html>
);
        server.send(200,"text/html",content); 


  });

  server.on("/settingn", []()
            {

    
   copyString(myConfig.mySSID,server.arg("ssid"),sizeof(myConfig.mySSID));
   copyString(myConfig.myPass,server.arg("pass"),sizeof(myConfig.myPass));
   copyString(myConfig.myDeviceName,server.arg("ascs"),sizeof(myConfig.myDeviceName));
//DEVICENAME||" + urlencode(myConfig.myDeviceName) + "|0$T|Company Code||"+urlencode(String(myConfig.myDeviceCode))+"|0$T|User ID||"+urlencode(String(myConfig.machineid))+"|0$T|On Time Delay||"+urlencode(String(myConfig.LockOpenTimer))   
   //copyString(myConfig.myDeviceCode,serverarg("servs"),sizeof(myConfig.myServer));
   myConfig.machineid=atoi(server.arg("ports").c_str());                      //myport is int so save int value 
   copyString(myConfig.myIP,server.arg("ips"), sizeof(myConfig.myIP));
   copyString(myConfig.myGateway,server.arg("gates"), sizeof(myConfig.myGateway));
   copyString(myConfig.myNetmask,server.arg("netmasks"), sizeof(myConfig.myNetmask));
   

   EEPROM.put(100, myConfig);
      
    /* writeEpromS(serverarg("ssid"), 400, 16);   
   //-------writeEpromS(String s,int address,int length)---------
    writeEpromS(serverarg("pass"), 416, 16);
    writeEpromS(serverarg("urlone"), 432, 70);
    writeEpromS(serverarg("host"), 0, 30);
    writeEpromI(atoi(serverarg("ip1").c_str()), 262); //1  //--- string to integer-----*/
    
    EEPROM.commit();
    ESP.wdtFeed();

    //Ser_println("ARG:"+serverarg("servs")+" Saved:"+myConfig.myServer);
    
    String content = "{\"Success\":\"saved to eeprom... reset to boot into new wifi\"}<script>document.location='/reboot';</script>";

  
  server.send(200, "text/html", content);
            });
  server.on("/id", []() {
    String s = "MySetID:"+String(ID)+"\n";
    server.send(200, "text/plain", s);  
  });

  server.on("/", []()
            {
              // send index.html
              //server.send(200, "text/html", F("<html><head><script>var connection = new WebSocket('ws://'+location.hostname+':81/', ['arduino']);connection.onopen = function () {  connection.send('Connect ' + new Date()); }; connection.onerror = function (error) {    console.log('WebSocket Error ', error);};connection.onmessage = function (e) {  console.log('Server: ', e.data);};function sendRGB() {  var r = parseInt(document.getElementById('r').value).toString(16);  var g = parseInt(document.getElementById('g').value).toString(16);  var b = parseInt(document.getElementById('b').value).toString(16);  if(r.length < 2) { r = '0' + r; }   if(g.length < 2) { g = '0' + g; }   if(b.length < 2) { b = '0' + b; }   var rgb = '#'+r+g+b;    console.log('RGB: ' + rgb); connection.send(rgb); }</script></head><body>LED Control:<br/><br/>R: <input id=\"r\" type=\"range\" min=\"0\" max=\"255\" step=\"1\" oninput=\"sendRGB();\" /><br/>G: <input id=\"g\" type=\"range\" min=\"0\" max=\"255\" step=\"1\" oninput=\"sendRGB();\" /><br/>B: <input id=\"b\" type=\"range\" min=\"0\" max=\"255\" step=\"1\" oninput=\"sendRGB();\" /><br/></body></html>"));
              
              server.send(200, "text/html", getCurrentStatus());
            });
  server.on("/devices", HTTP_GET, []()
            {
              String dev = "Device List <br>";
              struct deviceStruct *d = espalexa.extradevices;
              uint8_t t = 1;
              dev = dev + String(ID) + " " + myConfig.myDeviceName + "\r\n<br>";
              while (d != nullptr)
              {
                if (d->id > 0) //&& nowmillis-d->lastused<60000)
                {
                  t++;
                  dev = dev + "<a href='/forms?"+String(d->id)+"='>"+String(d->id) + "</a> " + d->deviceName + " "+String((nowmillis-d->lastused)/1000)+"\r\n<br>";
                  
                }
                d = d->next;
              }
              dev = dev + "Total Devices : " + String(t);
              char buffer[100];
              sprintf(buffer, ("<br>Socket: %d<br>Device %s<br>Memory: %d"),  webSocketClient.isConnected(),myConfig.myDeviceName,ESP.getFreeHeap());
              dev=dev+" "+String(buffer);
              server.send(200, "text/html", dev);
            });

  server.on("/refreshlist", HTTP_GET, []()
            {
              devicelist=1;
              server.send(200, "text/plain", "Refresh Ok");
            });

  server.on("/update", HTTP_GET, []()
            {
              server.send(200, "text/plain", "Wait updating page.");
              handleBinUpdate(1);
            });
  server.on("/lupdate", HTTP_GET, []()
            {
              server.send(200, "text/plain", "Wait updating page.");
              handleBinUpdate(2);
            });
  server.begin();
  espalexa.addDevice("Token", alphaChanged, EspalexaDeviceType::dimmable, 0); //non-dimmable device
  if (myConfig.myDeviceIdentification > 127)
    myConfig.myDeviceIdentification = 'T';
  espalexa.begin(&server, String(myConfig.myDeviceIdentification), myConfig.myDeviceName);
}

long lastgettime = 0;

int settimeonline(int hostint)
{
  if (nowmillis - lastgettime < 60000)
    return 0;
  lastgettime = nowmillis;
  WiFiClient client;
  const int httpPort = 80;
  String host = "27.54.182.52";

  if (!client.connect(host.c_str(), httpPort))
  {
#ifdef debugmode    
    Serial.println("Error Connecting");
#endif    
    return 1;
  }

  String url = "/time.php";

  client.print(String("GET ") + url + " HTTP/1.1\r\n" +
               "Host: ask4token.com\r\n" +
               "Connection: close\r\n\r\n");
  unsigned long timeout = millis();
  while (client.available() == 0)
  {
    if (millis() - timeout > 5000)
    {
      client.stop();
#ifdef debugmode      
      Serial.println(" Timeout connecting 1");
#endif      
      return 1;
    }
  }

  // Read all the lines of the reply from server and print them to Serial

  while (client.available())
  {
    String line = client.readStringUntil('\r');
    //content1+=line;
    //content1+="<br>";
    if (line.indexOf("DateSet:") > 0)
    {
      //content1=line;
      int myea = atoi(line.substring(11, 15).c_str());
      int mmon = atoi(line.substring(16, 18).c_str());
      int mday = atoi(line.substring(19, 21).c_str());
      int mhou = atoi(line.substring(22, 24).c_str());
      int mmin = atoi(line.substring(25, 27).c_str());
      int msec = atoi(line.substring(28, 30).c_str());
      //Rtc.GetDateTime();
#ifdef debugmode      
      Serial.println(line);
#endif    
      setTime(mhou, mmin, msec, mday, mmon, myea);

      client.stop();
      return 1;
    }
  }
  client.stop();

  return 1;
}
void sendAllDevices()
{
    struct deviceStruct *d=espalexa.extradevices;
    int kn=0;
    char msgn[100];
    if (webSocketClient.isConnected() && isConnected()){
      return;
    }else{
      return;
    }
    while (d!=nullptr){
        if (d->id>0 && nowmillis-d->lastused<60000)
        {
          //String msg = "DEVICES:" + String(d->id) + " " + d->deviceName + " " + String(d->deviceIden);
          sprintf(msgn,"DEVICES:%d %s %c",d->id,d->deviceName,d->deviceIden);
          if (webSocketClient.isConnected() && isConnected())
          webSocketClient.sendTXT(msgn);
          //delay(600);
          //sendToAll(msg, 2);
        }
        d=d->next;
    }
}
void removeExtra()
{
  //removeUnused();
    struct deviceStruct *d=espalexa.extradevices;
    int kn=0;
    if (d!=nullptr){
      while (d->next!=nullptr)
      {
        //extradevices=d->next;
        if (d->next->id==0 || nowmillis-d->next->lastused>180000)
        {
          struct deviceStruct *d1=d->next;
          d->next=d->next->next;
          espalexa.devcount--;
#ifndef MQTTNOTREQUIRED          
          Mysubscribe(d1->id,1);
#endif          
          free(d1);          
        }
        else
        {
          d=d->next;
          kn++;
          if (kn>espalexa.devcount) break;
        }            
      }
      d=espalexa.extradevices;
      if (d!=nullptr)
      {      
        if (d->id==0 || nowmillis-d->lastused>180000)
        {
          struct deviceStruct *d1=d;
          espalexa.extradevices=d->next;
          espalexa.devcount--;
#ifndef MQTTNOTREQUIRED          
          Mysubscribe(d1->id,1);
#endif          
          free(d1);
        }
      }
    }
    return;

}

String showScanResult()
{
  
  String a="$NEXT$Select$R|Select Settings|";
  //#Device Setting:2#Reboot:3#Reset:4#Reset1:5#ScanResult:6
  for (int8_t i = 0; i < scanResult; i++)
  {
    WiFi.getNetworkInfo(i, ssid, encType, rssi, bssid, channel, hidden);
    if (i>0)
      a+="#";
    a+=String(ssid)+" "+String(rssi)+":"+String(i+1);
  }
  a=a+"|1|0";
  //sendToAll(a,0);
  return a;
}

void myrun()
{
  //int8_t scanResult;
  unsigned long t = millis();
  nowmillis=millis();
  wl_status_t status;
  //delay(1);
  parse_out_loop();
  webSocket.loop();
  
  //if (webSocketClient.connected())
  if (isConnected())
    webSocketClient.loop();
  espalexa.loop();

#ifndef MQTTNOTREQUIRED
  if (amServer==1)
    mqttloop();
#endif

  server.handleClient();
  status = WiFi.status();
  if (ethercon==1) status=WL_CONNECTED;
  if ((firsttime < 120) && (t>30000) && (status!=WL_CONNECTED)) 
  {
      firsttime++;
      
      if (firsttime == 120)
      {
#ifdef debugmode        
        Serial.println("Wifi Multinetwork added ****************************");
#endif  
        if (myConfig.offline==true){      
          //addAP(String(MESHNETWORK+String(myConfig.asccode)).c_str(), "MESHPASSWORD");          
          if (myConfig.machineid>0)
            addAP(String(MESHNETWORK+String(myConfig.asccode)+String(myConfig.machineid-1)).c_str(), "MESHPASSWORD");
          //if (myConfig.machineid>1)
          //  addAP(String(MESHNETWORK+String(myConfig.asccode)+String(myConfig.machineid-2)).c_str(), "MESHPASSWORD");
          //if (myConfig.machineid>2)
          //  addAP(String(MESHNETWORK+String(myConfig.asccode)+String(myConfig.machineid-3)).c_str(), "MESHPASSWORD");
        }



      }
  }

  if ((t - last_10sec) > 5000)
  {
    if (devicelist==1)
    {
      devicelist = 0;
      //sendToAll("DEVICELIST",2);
    }
#ifdef NURSECALLING
#ifndef RS485
    sendnow = true;
#endif    
#endif
    //"2f402f80-da50-11e1-9b23-"+
    ///SSDP.setUUID(String(deviceList));
    if (ESP.getFreeHeap()<5100)
    {
      setup_AP(0);
      setup_AP(1);
    }

    counter++;
    bool ping = 1; //(counter % 2);
    
    //int i = webSocket.connectedClients(1);
    //DEBUG_WIFI_MULTI(("%d Connected websocket clients ping: %d M %d\n"), i, ping,ESP.getFreeHeap());
    last_10sec = t;
  }
  if (t < myruntime)
    return;
  if (t - myruntime < 1000)
    return;
  ;

  
  myruntime = t;
  //Serial.println("Myrun mode: "+String(myrunmode));
  removeExtra();
  
  
  if (ethercon==1) return;
  // Fast connect to previous WiFi on startup
  if (_firstRun)
  {
    _firstRun = false;

    // Check if previous WiFi connection saved
    if (strlen(WiFi.SSID().c_str()))
    {
#ifdef debugmode              
      DEBUG_WIFI_MULTI(("[WIFIM] Connecting saved WiFi\n"));
#endif      

      // Connect to previous saved WiFi
      WiFi.begin();

      // Wait for status change
      //status = waitWiFiConnect(5000);
    }
  }

  // Check connection state
  
  if (status == WL_CONNECTED)
  {
    if (firsttime<120) firsttime=0;
    if (WiFi.SSID() == "NETSOL")
    {
      if (t - netsoltime > 300000 && netsoltime > 0)
      {
        WiFi.disconnect();
        myrunmode = 0;
        return;
      }
    }
    else if (gettime == 0 & !WiFi.SSID().startsWith(MESHNETWORK) )
    {
#ifndef NURSECALLING
      gettime = settimeonline(0);
#else
      gettime = 1;
#endif
    }
    if (WiFi.status() == 3 && WiFi.localIP().toString() == "(IP unset)")
      WiFi.disconnect(true);
    myruncount = 0;
    return;
  }

  if (myrunmode == 0)
  {
#ifdef debugmode        
        Serial.println("myrunmode0");
#endif      
    // Clean previous scan
    //WiFi.mode(WIFI_AP_STA);
    WiFi.disconnect();
    WiFi.scanDelete();
    // Remove previous WiFi SSID/password
    WiFi.disconnect();
    // Start wifi scan in async mode
    WiFi.scanNetworks(true);
    myrunmode = 1;
    myruncount++;
    return;
  }

  if (myrunmode == 1)
  {
#ifdef debugmode        
        Serial.println("myrunmode1");
#endif      
    scanResult = WiFi.scanComplete();
    if (scanResult < 0)
      return;
    myrunmode = 2;
  }

  if (myrunmode == 2)
  {
#ifdef debugmode        
        Serial.printf("myrunmode2 %d\r\n",scanResult);
#endif      
    // Find known WiFi networks
    numNetworks = 0;
    for (int8_t i = 0; i < scanResult; i++)
    {
      // Get network information
      WiFi.getNetworkInfo(i, ssid, encType, rssi, bssid, channel, hidden);
#ifdef debugmode        
        Serial.printf("myrunmode2 %s\r\n",ssid);
#endif      

      // Check if the WiFi network contains an entry in AP list
      for (auto entry : _APlist)
      {
        // Check SSID
        if (ssid == entry.ssid)
        {
          // Known network
          known[numNetworks++] = i;
          if (numNetworks>19) break;
        }
      }
    }
    if (numNetworks == 0)
    {
      myrunmode = 3;
      for (uint8_t j = 0; j < _APlist.size(); j++)
      {
        auto &entry = _APlist[j];
#ifdef debugmode        
        Serial.printf("trying connecting to  %s\r\n",entry.ssid);
#endif      
        WiFi.begin(entry.ssid, entry.passphrase);        
        break;
      }
      myrunmodeindex=1;
      myruntime = myruntime + 30000;
      ssidconnected=0;
      return;
    }

    if (numNetworks == 0)
    {
      myrunmode = 0;
      myruntime = myruntime + 10000;
      return;
    }
    myrunmode = 3;
    // Sort WiFi networks by RSSI
    for (int i = 0; i < numNetworks; i++)
    {
      for (int j = i + 1; j < numNetworks; j++)
      {
        if (WiFi.RSSI(known[j]) > WiFi.RSSI(known[i]))
        {
          int8_t tmp;

          // Swap indices
          tmp = known[i];
          known[i] = known[j];
          known[j] = tmp;
        }
      }
    }
    myrunmodeindex = 0;
  }
  if (myrunmode == 3)
  {
#ifdef debugmode        
        Serial.println("myrunmode3");
#endif      
    if (myrunmodeindex == numNetworks)
    {
      myruncount++;
      if (myruncount > 15)
      {
        //addAP("NETSOL", "Netsol@123");
        myruncount = 0;
      }
      myrunmode = 0;
      myruntime = myruntime + 1000;
      return;
    }
    WiFi.getNetworkInfo(known[myrunmodeindex], ssid, encType, rssi, bssid, channel, hidden);

    for (uint8_t j = 0; j < _APlist.size(); j++)
    {
      auto &entry = _APlist[j];

      // Check SSID
      if (ssid == entry.ssid)
      {
#ifdef debugmode                
        DEBUG_WIFI_MULTI(("[WIFIM] Connecting %s\n"), entry.ssid);
#endif        

        // Connect to WiFi

        if (ssid == "NETSOL" && (WiFi.softAPgetStationNum() > 0 || myruncount < 10))
        {
          //DEBUG_WIFI_MULTI(F"Do Not connect to NETSOL as we have %d clients or runcount %d is less\n", WiFi.softAPgetStationNum(), myruncount);
        }
        else
          WiFi.begin(ssid, entry.passphrase, channel, bssid);
        ssidconnected=0;
        myrunmodeindex++;
        myruntime = myruntime + 30000;
        return;

        return;
      }
    }
#ifdef debugmode        
        Serial.println("myrunmode00");
#endif      

    myrunmode = 0;
    myruntime = myruntime + 1000;
    return;
    return;
  }

  return;
}
