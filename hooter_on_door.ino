#define ALPHACHANGE
#define MQTTNOTREQUIRED
#include <WebSocketsClient.h>
#include <SocketIOclient.h>

SocketIOclient webSocketIo;
//#endif
String path;
//#ifdef WEBSOCKETIO
void socketIOEvent(socketIOmessageType_t type, uint8_t * payload, size_t length);
//#endif




struct mySchedule
{
  int16_t hourminstart;
  int16_t hourminend;
  byte weekday;
  
  byte channel;
} ;
struct myconfig
{
  char mySSID[20];
  char myPass[20];
  char myIP[16];
  char myNetmask[16];
  char myGateway[16];
  char myLocalServer[16];
  char myDeviceName[20];

  int Fix;
  mySchedule schedule[10];
  byte type[8];
  //byte fansp[8];
  int timer[8];
  boolean offline;  
  char myServer[20];
  int myPort;
  char myDeviceIdentification;
 // uint32_t doorIndicatorId;
  int asccode;
  int machineid;
   boolean socketio;
 
} myConfig;

#define debugmode
#include "NewMeshN.h"

byte soc_connected=0;



#include <ESP8266HTTPClient.h>
#include <ESP8266httpUpdate.h>
int binupdate=0;


String tdinput1(String name, String value)
{
  return "<td><input type=\"text\" name=\"" + name + "\" size=16 value=\"" + value + "\" /></td>";
}




void update_started() {
  //Serial.println("CALLBACK:  HTTP update process started");
}

void update_finished() {
  //Serial.println("CALLBACK:  HTTP update process finished");
  
}

void update_progress(int cur, int total) {
  //Serial.printf("CALLBACK:  HTTP update process at %d of %d bytes...\n", cur, total);
  
}

void update_error(int err) {
  //Serial.printf("CALLBACK:  HTTP1 update fatal error code %d\n", err);

}

void processdata(String temp_s)
{
   if((char(temp_s[0])=='j') && (isDigit(char(temp_s[1]))==1)){
      byte in1=temp_s.indexOf(",");
      byte in=temp_s.indexOf(",",in1+1);
      int room = temp_s.substring(1,in1).toInt();
      int state = String(temp_s.charAt(in1+1)).toInt();
      String out1="Info: Room "+String(room)+" State "+String(state)+" "+temp_s+" ";
      debugdata(out1.c_str());
      if (room==myConfig.machineid)
      {
        debugdata("set indicator now");
        if(state == 2) state = 1;
        else if(state == 1) state = 2;
        
        //led_logic(room,state,0);
      }
   }  
}

void decodeString(const char *msm1, int isServer)
{
  String msm=String(msm1);
  debugdata(msm.c_str());
  //webSocket.broadcastTXT(msm.c_str());
  //#ifdef WEBSOCKET
  if (!myConfig.socketio){
    if(msm.indexOf("j")==0){
      processdata(msm);
    }
    if(msm.indexOf("os")>-1){
           
      byte in1=msm.indexOf(",");
      byte in=msm.indexOf(",",in1+1);
      String aa = msm.substring(in+1);
      if(aa.toInt()>0){
        if(aa==ID){
          byte r_ = msm.substring(2,in1).toInt();
          byte s_ = String(msm.charAt(in1+1)).toInt();
          if(s_ == 2) s_ = 1;
          else if(s_ == 1) s_ = 2;
          //webSocket.broadcastTXT(String("room"+String(r_)+"state"+String(s_)).c_str());
         // led_logic(r_,s_);
        }
        else if(webSocket.connectedClients()>0) {
          webSocket.broadcastTXT(msm.c_str());
        }
      }
    }
    else if(msm.indexOf("40/")>-1){
      webSocketClient.sendTXT(String("DOOR:"+ID).c_str());
    }
  }
 
  else if (msm=="SOCKETCLIENTCONNECTED")
  {
    //when i connect to mesh network socket
    if (!amServer)
    {
      soc_connected=0;
      //attach_flip(1);
    }
    
  }
  //msm=="CLIENTDISCONNECTED"  || 
  else if (msm == "DEVICEDISCONNECTED")
  { 
    
    //When wifi client disconnects from my ap network
    //when web socket client is disconnected from mesh network
    
    if (amServer)
    {   
      String make_url = "[\"disconnect\",{\"asccode\":" + String(myConfig.asccode) +"}]";    
      
#ifdef WEBSOCKETIO
      if (myConfig.socketio){
        webSocketIo.sendEVENT(make_url);
      }
#endif      

      soc_connected=2;    
      sendToAll("DEVICECONNECTED",2);
    }
    else
    {
      sendToAll("DEVICEDISCONNECTED",2);
    }    
    
  }
  else
  if (msm == "DEVICECONNECTED" || msm=="DEVICELIST")
  {
    if (!amServer)
    {
      soc_connected=0;
      //attach_flip(1);
    }
  }
  else if(msm.indexOf("update_status_ack")>-1){   //<------ temp if want to check data then deserialize
//    Ser_println("i am in updatestuats");
    //Ser_println("deatch");
    /*
    if(door_f == 1) {
       Ser_println(".attach(0.30, flip);");
       flipper.attach(0.30, flip);//300 mili sec
    }
    */
   
    //if (toi_f == 1) {
    //if((door_f==0)&&(disp_f==0)) toi_f=0;
    
    //}
  }
}

void sendFormData(int formno)
{
  String msg;
  if (formno==0)
    msg="FORM:"+String(formno)+"$NEXT$Select$R|Select Settings|Network Setting:1#Display Setting:2#Reboot:3#Reset:4#Reset1:5#ScanResult:6|1|0";
  else if (formno==1)
    msg="FORM:"+String(formno)+"$DONE$Network Settings$D|Network Mode|Online:0#Offline:1|"+urlencode(myConfig.offline?"1":"0")+"|0$T|SSID||"+urlencode(myConfig.mySSID)+"|0$P|Password||"+urlencode(myConfig.myPass)+"|0$T|IPAddress||"+urlencode(myConfig.myIP)+"|0$T|NETMASK||"+urlencode(myConfig.myNetmask)+"|0$T|GATEWAY||"+urlencode(myConfig.myGateway)+"|0$T|LOCALSERVER||"+urlencode(myConfig.myLocalServer)+urlencode(myConfig.socketio?"1":"0")+"|0";
  else if (formno==2)
  {
    msg = "FORM:" + String(formno) + "$DONE$Search Device Name$T|DEVICENAME||" + urlencode(myConfig.myDeviceName) +"|0";
  }
/*  
  else if (formno==6)
  {
   // msg = "FORM:" + String(formno) + showScanResult();
  }*/
  else 
    msg="";
  if (msg!="")
    sendToAll(msg.c_str(),0);
  return ;
}


void getFormData(const char *formdata1,int socketnumber)
{
  String formdata=String(formdata1);
  String msg;
  if (formdata.startsWith("RESPONSE:"))
    formdata=formdata.substring(9);
    
  msg="Working:";
  int formid=-1;
  char* command = strtok((char *)formdata.c_str(), " ");
  while (command != 0)
  {
      //msg+=String(command);
      char* separator = strchr(command, '|');
      if (separator != 0)
      {
          *separator = 0;
          int argk = atoi(command);
          ++separator;
          String argv= urldecode(String(separator));
          msg+="Form"+String(formid);
          //msg+=servoId;
          if (formid==1)
          {
            if (argk==0){  
              //SSID
              myConfig.offline=(argv=="1")?true:false;
              
              //writeEpromS(argv,0,16);            
            } else
            if (argk==1){  
              //SSID
              
              //writeEpromS(argv,0,16);
              copyString(myConfig.mySSID,argv,sizeof(myConfig.mySSID));
            }
            else if (argk==2){
              //Password
              
              //writeEpromS(argv,16,16);
              copyString(myConfig.myPass,argv,sizeof(myConfig.myPass));
              //readEpromS(0,16);
            }
            else if (argk==3){
              //IpAddress
              IPAddress apip;
              msg+=String(apip.fromString(argv.c_str()));
              writeEpromS(apip.toString(),32,16);//Required for use with meshmqtt
              copyString(myConfig.myIP,apip.toString(),sizeof(myConfig.myIP));
  
  
              //readEpromS(0,16);
            }
            else if (argk==4){
              //netmask
              IPAddress apip;
              msg+=String(apip.fromString(argv.c_str()));
              copyString(myConfig.myNetmask,apip.toString(),sizeof(myConfig.myNetmask));
              writeEpromS(apip.toString(),48,16);//Required for use with meshmqtt
              //readEpromS(0,16);
            }
            else if (argk==5){
              //gateway
              IPAddress apip;
              msg+=String(apip.fromString(argv.c_str()));
              writeEpromS(apip.toString(),64,16);//Required for use with meshmqtt
              copyString(myConfig.myGateway,apip.toString(),sizeof(myConfig.myGateway));
              //readEpromS(0,16);
            }
            else if (argk==6){
              //gateway
              IPAddress apip;
              msg+=String(apip.fromString(argv.c_str()));
              //writeEpromS(apip.toString(),80,16);
              copyString(myConfig.myLocalServer,apip.toString(),sizeof(myConfig.myLocalServer));
              //readEpromS(0,16);
            }
            if (argk==7){  
              //SSID
              myConfig.socketio=(argv=="1")?true:false;
              
              //writeEpromS(argv,0,16);            
            }               
          } 
          //else
          if (formid==0)
          {
            if (argk==0){  
              if (argv=="1")  
                sendFormData(1);
              else if (argv=="2")  
                sendFormData(2);
              else if (argv=="3")  
                ESP.reset();
              else if (argv=="6")  
                {
                  sendFormData(6);
                  return;
                }
              return;
              ///copyString(myConfig.myDeviceName,argv);
            }
          }
/*          if (formid==4)
          {
            if (itemId<1) continue;
            if (itemId>10) continue;
            msg+="argk"+String(argk);
            msg+="argv"+String(argv);
            //sendMessage(argv,socketnumber);
            //sendMessage("here",socketnumber);
            if (argk==0){
              myConfig.schedule[itemId - 1].weekday = atoi(argv.c_str());
            } else if (argk==1){
              myConfig.schedule[itemId - 1].channel = atoi(argv.c_str());
            } else if (argk==2){
              myConfig.schedule[itemId - 1].hourminstart = atoi(argv.c_str()) * 60 + atoi(argv.substring(argv.indexOf(':') + 1).c_str());
              ;
            } else if (argk==3){
              myConfig.schedule[itemId - 1].hourminend = atoi(argv.c_str()) * 60 + atoi(argv.substring(argv.indexOf(':') + 1).c_str());
              //itemId=0;
              Vdate[((itemId - 1) * 2)]=-1;
              Vdate[((itemId - 1) * 2)+1] = -1;
              EEPROM.put(100, myConfig);
              EEPROM.commit();
              //sendFormData(3,socketnumber);
              return;
            }
          } else */
          if (formid==2)
          {
            if (argk==0) {  

              copyString(myConfig.myDeviceName,argv,sizeof(myConfig.myDeviceName));
            }
            else if (argk==1){  

            }
            else if (argk==2){  

            }          
            else if (argk==3){  

            }                    
          }
          else if (formid == -1)
          {
            msg+="Form"+String(argk);
            formid=argk;
          }
          else
          {
            msg+=argv;
          }
      }
      command = strtok(NULL, " ");
  }
  
  
  msg+=" ";
  sendToAll(msg.c_str(),0);
  if (formid>=0)
  {
    EEPROM.put(100,myConfig);
    EEPROM.commit();    
    sendFormData(0);
  }
  return ;
}
char lastcurrentStatus[201];
unsigned long lastcurrenttime=0;

char *getCurrentStatus()
{
  WiFiClient client;
    String a="";
  String r="";
  if (nowmillis-lastcurrenttime<1000) return lastcurrentStatus;;
  lastcurrenttime=nowmillis;
  
  //String machineid=readEpromS(148,10);
  a="S1-9999:0:"+String(myConfig.myDeviceName)+" C"+String(WiFi.softAPgetStationNum()) ;  
  a = a + ",S2-0:0:Mem "+String(ESP.getFreeHeap()/1000) ;
#ifdef ether86
  a = a + ",S3-0:0:IP " + ((ethercon==1)?eth.localIP().toString():WiFi.localIP().toString())+" T" +String((int)(nowmillis/1000))+" v5.5";  
#else
  a = a + ",S3-0:0:IP " + WiFi.localIP().toString()+" T" +String((int)(nowmillis/1000))+" v5.6";  
#endif  
//  a = a + ",S4-0:0:MQTT "+String(client.connected());
  a = a + ",S4-0:0:MQTT "+String(client.connected())+" Web"+(myConfig.socketio?"IO ":"Soc ")+String(myConfig.myServer)+" "+String(webSocketClient.isConnected())+" "+String(webSocketIo.isConnected());
  strncpy(lastcurrentStatus,a.c_str(),200);
  //a=a+"\r\n";
  return lastcurrentStatus;
/*
  String a="";
  String r="";
  //String machineid=readEpromS(148,10);
  a="S1-9999:0:"+String(myConfig.myDeviceName);  
  //a = a + ",S2-0:0:" + ;
  a = a + ",S2-0:0:Clients " + String(WiFi.softAPgetStationNum()) ;
  a = a + ",S3-0:0:Status " + String(call_state) ;
  a = a + ",S4-0:0:Memory " + String(ESP.getFreeHeap()) ;
  a = a + ",S5-0:0:ECount " + String(espalexa.devcount) ;
 
  a = a + ",S6-0:0:[IOc]" + wsc_co+""+String(((millis()- lst_con)/1000)) ;//wsc_co
  a = a + ",S7-0:0:Version 1.3" ;
  a=a+"\r\n";
  return (char *)a.c_str();
  */
}

void handleBinUpdate(int local){

      Serial.println("checking for ota");
      WiFiClient client;
  
      // The line below is optional. It can be used to blink the LED on the board during flashing
      // The LED will be on during download of one buffer of data from the network. The LED will
      // be off during writing that buffer to flash
      // On a good connection the LED should flash regularly. On a bad connection the LED will be
      // on much longer than it will be off. Other pins than LED_BUILTIN may be used. The second
      // value is used to put the LED on. If the LED is on with HIGH, that value should be passed
      //ESPhttpUpdate.setLedPin(LED_BUILTIN, LOW);
#ifdef p10            
  dmd.end();   
#endif  
  
      // Add optional callback notifiers
      ESPhttpUpdate.onStart(update_started);
      ESPhttpUpdate.onEnd(update_finished); 
      ESPhttpUpdate.onProgress(update_progress);
      ESPhttpUpdate.onError(update_error);
//      ESPhttpUpdate.setTimeout(20000); 
      t_httpUpdate_return ret;
      if (local==2)
      {
          ret = ESPhttpUpdate.update(client, "http://192.168.11.4/project.php?d=Arduino/final_program&p=hooter_on_door");        
      }
      else
        //mqttservers[mqttserversnow]
        ret = ESPhttpUpdate.update(client, "http://ask4token.com/project.php?d=Arduino/final_program&p=hooter_on_door");
      // Or:
      //t_httpUpdate_return ret = ESPhttpUpdate.update(client, "server", 80, "file.bin");
  
      switch (ret) {
        case HTTP_UPDATE_FAILED:
        
        #ifdef debugmode 
          Serial.printf("HTTP_UPDATE_FAILD Error (%d): %s\n", ESPhttpUpdate.getLastError(), ESPhttpUpdate.getLastErrorString().c_str());
        #endif
          break;
  
        case HTTP_UPDATE_NO_UPDATES:
        #ifdef debugmode 
          Serial.println("HTTP_UPDATE_NO_UPDATES");
        #endif
          break;
  
        case HTTP_UPDATE_OK:
        #ifdef debugmode 
          Serial.println("HTTP_UPDATE_OK");
        #endif
          break;
      }
    
}

void setup() {
  Serial.begin(1000000);
  Serial.println("----------setup___");
  EEPROM.begin(4096);
  delay(10);
  ESP.wdtEnable(20000); // make the watch dog timeout longer
  ESP.wdtFeed(); yield();
 
  pinMode(0,INPUT_PULLUP);
  if(myConfig.Fix != 21){
//     copyString(myConfig.mySSID, "emb_10", sizeof(myConfig.mySSID)); //test_ms10//NeTe
//    copyString(myConfig.myPass, "NETSOL@123ms", sizeof(myConfig.myPass));  //nEtE@123MS
    copyString(myConfig.mySSID, "NETE_5G", sizeof(myConfig.mySSID)); //test_ms10//NeTe
    copyString(myConfig.myPass, "Nete@123#", sizeof(myConfig.myPass));  //nEtE@123MS
    copyString(myConfig.myIP, "192.168.10.144", sizeof(myConfig.myIP));
    copyString(myConfig.myNetmask, "255.255.248.0", sizeof(myConfig.myNetmask));
    copyString(myConfig.myGateway, "192.168.11.244", sizeof(myConfig.myGateway));
    copyString(myConfig.myLocalServer, "", sizeof(myConfig.myLocalServer));
    copyString(myConfig.myDeviceName, F("token SK 123"), sizeof(myConfig.myDeviceName));
     myConfig.myDeviceIdentification='C';
     myConfig.asccode=1;  //<----------------123456
    myConfig.machineid=2;
    myConfig.Fix = 21 ;
      Serial.println("my config");
     EEPROM.put(100, myConfig);
     EEPROM.commit();
  }
 startconnection();


 
}


void loop() {
 
  if (binupdate)
  {
    handleBinUpdate(binupdate);
    binupdate=0;    
  }
  myrun();
  
  delay(1);
  yield();



}
