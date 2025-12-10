#define ALPHACHANGE
#define MQTTNOTREQUIRED
#include <WebSocketsClient.h>
#include <SocketIOclient.h>
#include "ArduinoJson.h"

SocketIOclient webSocketIo;
//#endif
String path;
//#ifdef WEBSOCKETIO
void socketIOEvent(socketIOmessageType_t type, uint8_t * payload, size_t length);
//#endif
#define ether86
#define debugmode
#define NURSECALLNEW 


#define PCF8574_LOW_MEMORY
#include <Wire.h> 
#include "PCF8574.h"

byte detect_i2c_add(byte add1,byte add2){
  byte error;
  Wire.begin();
  delay(1);
  Wire.beginTransmission(add1);
    error = Wire.endTransmission();
    if(error==0)return add1;
    else return add2;
}

PCF8574 pcf8574(detect_i2c_add(0x38,0x27));

#define MAX_VALUES 50 


String socket_payload="";
bool sock_event = 0;
int door_st = 0;
int room_status[100]={0};//50
int room_num[100]={0};//50
int door_state[MAX_VALUES]={0};
bool hooter_on=0;
unsigned long hooter_start=0;
//int zone1[MAX_VALUES] = {0};
//int zone2[MAX_VALUES] = {0};
//int zone3[MAX_VALUES] = {0};
//int zone4[MAX_VALUES] = {0};
//int zone5[MAX_VALUES] = {0};
//int zone6[MAX_VALUES] = {0};
int no_room_zone1 = 0;
int no_room_zone2 = 0;
int no_room_zone3 = 0;
int no_room_zone4 = 0;
int no_room_zone5 = 0;
int no_room_zone6 = 0;

#define Sdebug

#ifdef Sdebug
#define Ser Serial
#define Ser_println Ser.println
#define Ser_print Ser.print
#define Ser_printf Ser.printf
#else
#define Ser_println // 
#define Ser_println(a) debugdata(String(a).c_str())
#define Ser_print //
#define Ser_printf //
#endif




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
  uint32_t doorIndicatorId;
  int asccode;
  int machineid;
  int toiletid;
   boolean socketio;
    int Indicator_timer;
  boolean default_led ;
  boolean direct_code_blue ;
  bool allowReboot;
//  int zone1[MAX_VALUES];
//  int zone2[MAX_VALUES];
//  int zone3[MAX_VALUES];
//  int zone4[MAX_VALUES];
//  int zone5[MAX_VALUES];
//  int zone6[MAX_VALUES];
  char zone_1[50];
  char zone_2[50];
  char zone_3[50];
  char zone_4[50];
  char zone_5[50];
  char zone_6[50];
//  String zone_2 = "";
//  String zone_3 = "";
//  String zone_4 = "";
//  String zone_5 = "";
//  String zone_6 = "";

 
} myConfig;

#define debugmode
#include "NewMeshN.h"

byte soc_connected=0;



#include <ESP8266HTTPClient.h>
#include <ESP8266httpUpdate.h>
int binupdate=0;

#define MAX_VALUES 50      // set your required size

int values[MAX_VALUES];     // output array


int getZoneIndex(int num) {

  if (isNumInRangeChar(num, myConfig.zone_1)) return 1;
  if (isNumInRangeChar(num, myConfig.zone_2)) return 2;
  if (isNumInRangeChar(num, myConfig.zone_3)) return 3;
  if (isNumInRangeChar(num, myConfig.zone_4)) return 4;
  if (isNumInRangeChar(num, myConfig.zone_5)) return 5;
  if (isNumInRangeChar(num, myConfig.zone_6)) return 6;

  return 0; // not found in any zone
}



bool isNumInRangeChar(int num, const char *rangeStr) {
  String s = String(rangeStr);  // convert to String for easy parsing
  s.trim();

  while (s.length() > 0) {
    int commaIndex = s.indexOf(',');
    String token;

    if (commaIndex == -1) {
      token = s;
      s = "";
    } else {
      token = s.substring(0, commaIndex);
      s = s.substring(commaIndex + 1);
    }

    token.trim();
    int dashIndex = token.indexOf('-');

    if (dashIndex != -1) {
      int start = token.substring(0, dashIndex).toInt();
      int end   = token.substring(dashIndex + 1).toInt();
      if (num >= start && num <= end)
        return true;
    } else {
      if (num == token.toInt())
        return true;
    }
  }

  return false;
}



//int find_zone(int rum){
//int a = 0;  
//  if(no_room_zone1>0){  
//  for (int i = 1; i <=no_room_zone1; i++) {
//      if (myConfig.zone1[i] == rum) {
//          a=1;   // found
//      }
//    }    
//  }
//  else if(no_room_zone2>0){
//    for (int i = 1; i <=no_room_zone2; i++) {
//      if (myConfig.zone2[i] == rum) {
//          a=2;   // found
//      }
//    }
//  }
//  else if(no_room_zone3>0){
//    for (int i = 1; i <= no_room_zone3; i++) {
//      if (myConfig.zone3[i] == rum) {
//          a=3;   // found
//      }
//    }
//  }
//  else if(no_room_zone4>0){
//    for (int i = 1; i <= no_room_zone4; i++) {
//      if (myConfig.zone4[i] == rum) {
//          a=4;   // found
//      }
//    }
//  }
//  else if(no_room_zone5>0){
//    for (int i = 1; i <= no_room_zone5; i++) {
//      if (myConfig.zone5[i] == rum) {
//          a=5;   // found
//      }
//    }
//  }
//  else if(no_room_zone6>0){
//    for (int i = 1; i <= no_room_zone6; i++) {
//      if (myConfig.zone6[i] == rum) {
//          a=6;   // found
//      }
//    }
//  }
//  Ser_println("zone: "+String(a));
//  return a;
//}
//int parseRangeToArray(String input, int out[],int z) {
//  int count = 0;
//  if(z==1)
//  while (input.length() > 0) {
//    int commaIndex = input.indexOf(',');
//
//    String token;
//    if (commaIndex == -1) {
//      token = input;
//      input = "";
//    } else {
//      token = input.substring(0, commaIndex);
//      input = input.substring(commaIndex + 1);
//    }
//
//    token.trim();
//    int dashIndex = token.indexOf('-');
//
//    // Handle range: "a-b"
//    if (dashIndex != -1) {
//      int start = token.substring(0, dashIndex).toInt();
//      int end   = token.substring(dashIndex + 1).toInt();
//      Ser_println("start index: "+String(start));
//      Ser_println("end index: "+String(end));
//      
//      for (int i = start; i <= end; i++) {
//        if (count < MAX_VALUES) {
//          out[count++] = i;
//        }
//      }
//    } 
//    // Handle single number
//    else {
//      if (count < MAX_VALUES) {
//        out[count++] = token.toInt();
//      }
//    }
//  }
//  Ser_println("total room :"+String(count));
//  return count; // total filled values
//}


void pcf_out(bool on,int room){
  if(on){
     Ser_println("----------------hooter on--------------------");
     pcf8574.digitalWrite(room-1,HIGH);
     hooter_start = millis();
  }
  else{
    Ser_println("----------------hooter off--------------------");
     pcf8574.digitalWrite(room-1,LOW);
     hooter_start = millis();
  }
}

void sock_check(){
  if(socket_payload.indexOf("update_status_ack")>-1){   //<------ temp if want to check data then deserialize
    //webSocket.broadcastTXT(socket_payload);
    //Ser_println("deatch");
    /*
    if(door_f == 1) {
       Ser_println(".attach(0.30, flip);");
       flipper.attach(0.30, flip);//300 mili sec
    }*/
    
    
  }
  else if(socket_payload.indexOf("rm_status_update")>-1){
    Ser_println("in rm_status_update "+String(ID));
    DynamicJsonDocument doc(1024);
    DeserializationError error = deserializeJson(doc, socket_payload);
    if(error) {
        Ser_print(F("deserializeJson() failed: "));
        Ser_println(error.c_str());
        return;
    }
    
    String eventName = doc[0];
    
    int id_ = doc[1]["room_group_id"].as<float>();
    
    if(id_ == myConfig.doorIndicatorId){
      int room_ = doc[1]["id"];
      int status_ = doc[1]["status"];
      if(status_ == 2) status_ = 1;
      else if(status_ == 1) status_ = 2;
      Ser_println("room "+String(room_)+" status: "+String(status_));
      debugdata("led logic 2");
      //led_logic(room_,status_);      
    }
    else if(webSocket.connectedClients()>0) {
      webSocket.broadcastTXT(socket_payload.c_str());
    }
  }
  else if(socket_payload.indexOf("door_room_list")>-1){
    Ser_println("in door_room_list "+String(ID));
    DynamicJsonDocument doc(1024);
    DeserializationError error = deserializeJson(doc, socket_payload);
    if(error) {
        Ser_print(F("deserializeJson() failed: "));
        Ser_println(error.c_str());
        return;
    }
    
    String eventName = doc[0];
    
    int id_ = doc[1]["id"].as<int>();
    Ser_println("ID :"+String(id_));
    if(id_ == myConfig.doorIndicatorId){
      int sz = doc[1]["rooms"].size();
      Ser_println("number of rooms:"+String(sz));

      for(int q=0;q<sz;q++){
        room_num[q] = doc[1]["rooms"][q]["id"].as<int>();
        room_status[q] = doc[1]["rooms"][q]["status"].as<int>();
        if(room_status[q] == 2) room_status[q] = 1;
        else if(room_status[q] == 1) room_status[q] = 2;
        Ser_println("room "+String(room_num[q])+" status: "+String(room_status[q]));
      }
      debugdata("led logic 3");
//      led_logic();
    }
    else if(webSocket.connectedClients()>0) {
      webSocket.broadcastTXT(socket_payload.c_str());
    }
  }
}
#ifdef WEBSOCKETIO
void socketIOEvent(socketIOmessageType_t type, uint8_t * payload, size_t length) {
    switch(type) {
        case sIOtype_DISCONNECT:
             
            if (socketconnectedio==0){wsc_co = "Disconnect"; return;}
            socketconnectedio=0;
            soc_connected = 0;
            #ifndef RS485
            attach_flip(0.4);
            #endif
            lst_con = millis();
            Ser_printf("[IOc] Disconnected!\n");
            //sendToAll("Disconnected",0);
            break;
        case sIOtype_CONNECT:
            socketconnectedio=1;
            lst_con = millis();
            wsc_co = " Connected ";
            Ser_printf("[IOc] Connected to url: %s\n", payload);
            sendToAll("DEVICECONNECTED",2);
            rebootTime=30000;
            // join default namespace (no auto join in Socket.IO V3)
            webSocketIo.send(sIOtype_CONNECT, "/");
            soc_connected=2;
            disp_f=1;
            
            break;
        case sIOtype_EVENT:
        {
          char * sptr = NULL;
          //int id = strtol((char *)payload, &sptr, 10);
          
          Ser_printf("[IOc] get event: %s\n", payload);
          
          if(length >10){
            sock_event = 1;
            socket_payload = String((char *)payload);
          }
          else if(socket_payload == "3"){
            Ser_println("Pong");
            ping_cnt = 0;
          }
          /*
            char * sptr = NULL;
            int id = strtol((char *)payload, &sptr, 10);
            Ser_printf("[IOc] get event: %s id: %d\n", payload, id);
            if(id) {
                payload = (uint8_t *)sptr;
            }
            DynamicJsonDocument doc(1024);
            DeserializationError error = deserializeJson(doc, payload, length);
            if(error) {
                Ser_print(F("deserializeJson() failed: "));
                Ser_println(error.c_str());
                return;
            }
            
            String eventName = doc[0];
            Ser_printf("[IOc] event name: %s\n", eventName.c_str());

            // Message Includes a ID for a ACK (callback)
            if(id) {
                // creat JSON message for Socket.IO (ack)
                DynamicJsonDocument docOut(1024);
                JsonArray array = docOut.to<JsonArray>();
                
                // add payload (parameters) for the ack (callback function)
                JsonObject param1 = array.createNestedObject();
                param1["now"] = millis();

                // JSON to String (serializion)
                String output;
                output += id;
                serializeJson(docOut, output);

                // Send event        
                webSocketIo.send(sIOtype_ACK, output);
            }
            */
        }
            break;
        case sIOtype_ACK:
            Ser_printf("[IOc] get ack: %u\n", length);
            hexdump(payload, length);
            break;
        case sIOtype_ERROR:
            Ser_printf("[IOc] get error: %u\n", length);
            hexdump(payload, length);
            break;
        case sIOtype_BINARY_EVENT:
            Ser_printf("[IOc] get binary: %u\n", length);
            hexdump(payload, length);
            break;
        case sIOtype_BINARY_ACK:
            Ser_printf("[IOc] get binary ack: %u\n", length);
            hexdump(payload, length);
            break;
    }
}
#endif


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
     // if (room==myConfig.machineid)
     // {
        
//        if(state == 2) state = 1;
//        else if(state == 1) state = 2;
       if(state==4){
        hooter_on =1; 
        int d = getZoneIndex(room);
        debugdata(String("code blue alert on zone: "+String(d)).c_str());
        door_state[room]=room;        
        pcf_out(1,d);
       }
       else if(state!=4){
        hooter_on =0; 
        if(door_state[room]==room){
          door_state[room] = 0;
          int d = getZoneIndex(room);
          pcf_out(0,d);
        }
        
       }
        //led_logic(room,state,0);
      //}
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
    msg="FORM:"+String(formno)+"$NEXT$Select$R|Select Settings|Network Setting:1#Device Setting:2#Zone setting:3#Reboot:4#Reset1:5#ScanResult:6#Info:7|1|0";
  else if (formno==1)
    msg="FORM:"+String(formno)+"$DONE$Network Settings$D|Network Mode|Online:0#Offline:1|"+urlencode(myConfig.offline?"1":"0")+"|0$T|SSID||"+urlencode(myConfig.mySSID)+"|0$P|Password||"+urlencode(myConfig.myPass)+"|0$T|IPAddress||"+urlencode(myConfig.myIP)+"|0$T|NETMASK||"+urlencode(myConfig.myNetmask)+"|0$T|GATEWAY||"+urlencode(myConfig.myGateway)+"|0$T|LOCALSERVER||"+urlencode(myConfig.myLocalServer)+"|0$D|Socket Type|Android App:0#Linux Server:1|"+urlencode(myConfig.socketio?"1":"0")+"|0$T|Indicator_timer||"+urlencode(String(myConfig.Indicator_timer))+"|0$D|Allow Reboot|No:0#Yes:1|"+urlencode(myConfig.allowReboot==1?"1":"0")+"|0";
  else if (formno==2)
  {
    msg = "FORM:" + String(formno) + "$DONE$Search Device Name$T|DEVICENAME||" + urlencode(myConfig.myDeviceName) + "|0$T|Company Code||"+urlencode(String(myConfig.asccode))+"|0$T|Room ID||"+urlencode(String(myConfig.machineid)) ;
    msg+= "|0$T|Toilet ID||"+urlencode(String(myConfig.toiletid))+"|0$T|My Server||"+urlencode(String(myConfig.myServer))+"|0$T|Server Port||"+urlencode(String(myConfig.myPort))+"|0$T|Door Indicator Id||"+urlencode(String(myConfig.doorIndicatorId))+ "|0";
    msg += "|0$D|Direct Code Blue Enable|Enable:1#Disable:0|" + urlencode(myConfig.direct_code_blue?"1":"0")+ "|0" ;
    #ifdef RS485
    msg += "$D|New 485 Module|Yes:1#No:0|" + urlencode(myConfig.new485Module?"1":"0") +"|0$D|New Protocol|Yes:1#No:0|" + urlencode(myConfig.newProtocol?"1":"0") +"|0";
    #endif
  }
  else if(formno==3){//4
    msg = "FORM:" + String(formno) +"$DONE$Zone Settings$T|Zone 1||" + urlencode(myConfig.zone_1) + "|0$T|Zone 2||"+ urlencode(myConfig.zone_2)+ "|0$T|Zone 3||"+ urlencode(myConfig.zone_3)+ "|0$T|Zone 4||"+ urlencode(myConfig.zone_4)+ "|0$T|Zone 5||"+ urlencode(myConfig.zone_5)+ "|0$T|Zone 6||"+ urlencode(myConfig.zone_6)+"|0" ; 
  }
  else if (formno==6)
  {
    msg = "FORM:" + String(formno) + showScanResult();
  }
//  else if (formno==7)
//  {
//   msg = "FORM:" + String(formno) + String(showInfo());
//  }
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
            } else
            if (argk==7){  
              //SSID
              myConfig.socketio=(argv=="1")?true:false;
              
              //writeEpromS(argv,0,16);            
            }
//            if(argk==8){
//              myConfig.Indicator_timer = atoi(argv.c_str());
//              interval1 = myConfig.Indicator_timer*10000 ;            
//            }   
            if(argk==8){
              myConfig.allowReboot=(argv=="1")?true:false;          
            }               
          } else
          if (formid==0)
          {
            if (argk==0){  
              if (argv=="1")  
                sendFormData(1);
              else if (argv=="2")  
                sendFormData(2);
              else if (argv=="4") //3
              {delay(100);
                 ESP.restart();
                ESP.reset();
                }
                //sendFormData(3);
              else if (argv=="3")  //4
                { 
                    sendFormData(3);//4
//                  myConfig.offline=true;
//                  //copyString(myConfig.mySSID,"Avant BKG",sizeof(myConfig.mySSID));                  
//                  //copyString(myConfig.myPass,"Avant@72",sizeof(myConfig.myPass));
//
//                  copyString(myConfig.mySSID,"NETE_5G",sizeof(myConfig.mySSID));
//                  copyString(myConfig.myPass,"Nete@123#",sizeof(myConfig.myPass));
//
//                  copyString(myConfig.myIP, "", sizeof(myConfig.myIP));
//                  copyString(myConfig.myNetmask, "", sizeof(myConfig.myNetmask));
//                  copyString(myConfig.myGateway, "", sizeof(myConfig.myGateway));
//                  
//                  EEPROM.put(100, myConfig);
//                  EEPROM.commit();
//                  ESP.reset();
                }
              else if (argv=="5")  
                {
//                  myConfig.offline=true;
//                  //copyString(myConfig.mySSID,"NETE_5G1",sizeof(myConfig.mySSID));
//                  //copyString(myConfig.myPass,"Nete@123#",sizeof(myConfig.myPass));
//                  copyString(myConfig.mySSID,String(MESHNETWORK+String(myConfig.asccode)+String(myConfig.machineid-1)),sizeof(myConfig.mySSID));
//                  //copyString(myConfig.mySSID,String(MESHNETWORK+String(myConfig.asccode)),sizeof(myConfig.mySSID));
//                  copyString(myConfig.myPass,"MESHPASSWORD",sizeof(myConfig.myPass));
//                  //copyString(myConfig.myIP, "192.168."+String(100+myConfig.machineid-1)+"."+String(120+myConfig.machineid), sizeof(myConfig.myIP));
//                  //copyString(myConfig.myNetmask, "255.255.255.0", sizeof(myConfig.myNetmask));
//                  //copyString(myConfig.myGateway, "192.168."+String(100+myConfig.machineid-1)+".1", sizeof(myConfig.myGateway));
//                  EEPROM.put(100, myConfig);
//                  EEPROM.commit();
//                  ESP.reset();
                }
              else if (argv=="6")  
                {
                  sendFormData(6);
                  return;
                }
              return;
              ///copyString(myConfig.myDeviceName,argv);
            }
          } else
          if (formid==4)//3
          {
            if (argk==0){  
              //if (argv=="2")  
              itemId=atoi(argv.c_str());
              sendFormData(4);
              return;
            }          
          } else
          if (formid==5)
          {
            if (argk >=0 && argk<8) {
              
              for(byte i=0;i<8;i++)
              {
                if (myConfig.type[i]==5 || myConfig.type[i]==6)
                {
                  if (argk==0)  
                  {
                    myConfig.timer[i] = atoi(argv.c_str());            
                    break;
                  }
                  else
                    argk--;   
                }
                
              }
              
            }
          } else
          if (formid==3)//4
          {
            if(argk == 0){
              copyString(myConfig.zone_1,argv, sizeof(myConfig.zone_1));             
              //no_room_zone1 = parseRangeToArray(argv,myConfig.zone1,1);
            }
            if(argk == 1){
             copyString(myConfig.zone_2,argv, sizeof(myConfig.zone_2)); 
              // no_room_zone2 = parseRangeToArray(argv,myConfig.zone2);
            }
            if(argk == 2){
             copyString(myConfig.zone_3,argv, sizeof(myConfig.zone_3)); 
               //no_room_zone3 = parseRangeToArray(argv,myConfig.zone3);
            }
            if(argk == 3){
              copyString(myConfig.zone_4,argv, sizeof(myConfig.zone_4)); 
             //  no_room_zone4 = parseRangeToArray(argv,myConfig.zone4);
            }
            if(argk == 4){
             copyString(myConfig.zone_5,argv, sizeof(myConfig.zone_5)); 
           //    no_room_zone5 = parseRangeToArray(argv,myConfig.zone5);
            }
            if(argk == 5){
              copyString(myConfig.zone_6,argv, sizeof(myConfig.zone_6)); 
//               no_room_zone6 = parseRangeToArray(argv,myConfig.zone6);
            }
          } else 
          if (formid==2)
          {
            if (argk==0) {  
              //SSID
              //mesh.Myssid=argv;
              //writeEpromS(argv,96,16);
              copyString(myConfig.myDeviceName,argv,sizeof(myConfig.myDeviceName));
            }
            else if (argk==1){  
              //SSID
              //mesh.Myssid=argv;
              //writeEpromS(argv,132,16);
              myConfig.asccode=atoi(argv.c_str());
            }
            else if (argk==2){  
              //SSID
              //mesh.Myssid=argv;
              //writeEpromS(argv,148,16);
              myConfig.machineid=atoi(argv.c_str());
            }          
            else if (argk==3){  
              myConfig.toiletid=atoi(argv.c_str());
            }                    
            else if (argk==4){  
              copyString(myConfig.myServer,argv,sizeof(myConfig.myServer));
             }
            else if (argk==5){  
              myConfig.myPort=atoi(argv.c_str());
            }
            else if (argk==6){  
              myConfig.doorIndicatorId=atoi(argv.c_str());
            }          
//            else if (argk==7){  
//              myConfig.color_row_frnt=atoi(argv.c_str());
//            } 
//            else if (argk==8){  
//              myConfig.color_row_toi=atoi(argv.c_str());
//            } 
//            else if (argk==9){  
//              myConfig.color_row_indi=atoi(argv.c_str());
//            }
            else if (argk==10){ 
              myConfig.direct_code_blue=(argv=="1")?true:false; 
              //myConfig.color_row_toi=atoi(argv.c_str());
            } 
//            else if (argk==11){
//              myConfig.default_led=(argv=="1")?true:false;  
//              // myConfig.color_row_indi=atoi(argv.c_str());
//            }
//          else if (argk==12){
//         myConfig.ledBrightness= atoi(argv.c_str());
//         
//        } else if (argk==13){
//         myConfig.new485Module= (argv=="1")?true:false;  ;         
//        }     else if (argk==14){
//         myConfig.newProtocol= (argv=="1")?true:false;  ;
//         
//        }     
            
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
    EEPROM.put(1000,myConfig);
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
  a = a + ",S3-0:0:IP " + ((ethercon==1)?eth.localIP().toString():WiFi.localIP().toString())+" T" +String((int)(nowmillis/1000))+" v6.3";  
#else
  a = a + ",S3-0:0:IP " + WiFi.localIP().toString()+" T" +String((int)(nowmillis/1000))+" v6.3";  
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
          ret = ESPhttpUpdate.update(client, "http://192.168.11.4/project.php?d=Arduino/final_program/Nurse&p=hooter_on_door");        
      }
      else
        //mqttservers[mqttserversnow]
        ret = ESPhttpUpdate.update(client, "http://ask4token.com/project.php?d=Arduino/final_program/Nurse&p=hooter_on_door");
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
 
 
 
 
  
  if(myConfig.Fix != 23){
//     copyString(myConfig.mySSID, "emb_10", sizeof(myConfig.mySSID)); //test_ms10//NeTe
//    copyString(myConfig.myPass, "NETSOL@123ms", sizeof(myConfig.myPass));  //nEtE@123MS
    copyString(myConfig.mySSID, "NETE_5G", sizeof(myConfig.mySSID)); //test_ms10//NeTe
    copyString(myConfig.myPass, "Nete@123#", sizeof(myConfig.myPass));  //nEtE@123MS
    copyString(myConfig.myIP, "192.168.10.148", sizeof(myConfig.myIP));
    copyString(myConfig.myNetmask, "255.255.248.0", sizeof(myConfig.myNetmask));
    copyString(myConfig.myGateway, "192.168.11.244", sizeof(myConfig.myGateway));
    copyString(myConfig.myLocalServer, "", sizeof(myConfig.myLocalServer));
    copyString(myConfig.myDeviceName, F("hooter"), sizeof(myConfig.myDeviceName));
    copyString(myConfig.myServer,"192.168.8.42", sizeof(myConfig.myServer));
    myConfig.myPort = 8090;
     myConfig.myDeviceIdentification='C';
     myConfig.asccode=1;  //<----------------123456
    myConfig.machineid=2;
    myConfig.Fix = 22 ;
    myConfig.Indicator_timer = 5;
      Serial.println("my config");
     EEPROM.put(1000, myConfig);
     EEPROM.commit();
  }
 startconnection(); 

  for(int i=0;i<8;i++) {
    pcf8574.pinMode(i, OUTPUT,LOW);
  }
  pcf8574.begin();
}


void loop() {
 
  if (binupdate)
  {
    handleBinUpdate(binupdate);
    binupdate=0;    
  }
  myrun();
  if(sock_event==1){
    sock_event = 0;
    sock_check();
    socket_payload = "";
  }

  //if(hooter_on && millis()-hooter_start >=2000){
   // pcf_out(0,room);
  //}
  
  delay(1);
  yield();



}
