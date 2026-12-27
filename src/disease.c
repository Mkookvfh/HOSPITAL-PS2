#include "game.h"
#include "map.h"
#include "economy.h"

/* Disease data schema: id is the stable enum index; diagnosticRooms is a
   bitmask of existing room types required before the illness can appear. */
typedef struct {
 const char *name,*description,*symptom,*treatment,*announcement;
 int room,diagnosticRooms,baseTime,baseCost,cureFee,severity,patienceDrain;
 int contagious,minReputation,minUpgradePoints,diagnosisThreshold,diagnosisSteps;
} DiseaseDef;
static const DiseaseDef diseaseDefs[DISEASES]={
 {"อาการทั่วไป","ผู้ป่วยคิดว่าอาจไม่มีอะไรผิดปกติ",
  "เครื่องหมายถูกสีเขียวขนาดเล็ก","พลาสเตอร์และชาสมุนไพร","พบผู้ป่วยอาการทั่วไป",
  3,DIAG_RECEPTION,5,25,120,1,1,0,0,0,60,1},
 {"คิ้วไม่สามัคคี","คิ้วทั้งสองข้างเริ่มขยับไปคนละทิศ",
  "คิ้วข้างหนึ่งชี้ขึ้น อีกข้างชี้ไปที่เครื่องขนม","ส้อมเสียงจัดทรงคิ้ว","พบอาการคิ้วไม่สามัคคี",
  3,DIAG_RECEPTION|DIAG_CLINIC,8,45,220,2,1,0,20,1,70,1},
 {"โรคพิกเซลย้อนยุค","ร่างกายผู้ป่วยเริ่มกลายเป็นภาพพิกเซล",
  "มีลายพิกเซลและขอบกะพริบ","เครื่องปรับพิกเซล","โรคพิกเซลต้องเข้าห้องรักษา",
  3,DIAG_RECEPTION|DIAG_CLINIC|DIAG_WARD,12,100,420,3,2,0,40,2,85,2},
 {"อาการวิกฤต","อาการหายากที่คิดว่าตัวเองเป็นผู้จัดการโรงพยาบาล",
  "มีสัญลักษณ์เตือนสีแดงเหนือศีรษะ","เครื่องพยุงฉุกเฉิน","แจ้งเตือนผู้ป่วยอาการวิกฤต",
  3,DIAG_RECEPTION|DIAG_CLINIC|DIAG_WARD,17,180,760,4,3,1,75,4,95,2},
 {"สมองเด้งดึ๋ง","ความคิดของผู้ป่วยมาถึงก่อนศีรษะเล็กน้อย",
  "ศีรษะเด้งและเดินอย่างร่าเริง","หมวกกันกระแทกปรับสปริง","พบผู้ป่วยสมองเด้งดึ๋ง",
  3,DIAG_RECEPTION|DIAG_CLINIC,7,40,190,2,1,0,30,1,75,1},
 {"ไข้แสงจันทร์","ผู้ป่วยเรืองแสงและคิดว่าโคมไฟทุกดวงคือดวงจันทร์",
  "มีแสงคล้ายหลอดไฟลอยเหนือศีรษะ","เครื่องปรับสมดุลแสงจันทร์","พบผู้ป่วยไข้แสงจันทร์",
  3,DIAG_RECEPTION|DIAG_CLINIC|DIAG_WARD,10,85,360,3,2,0,60,3,90,2}
};
const char *game_disease_name(int d){return d>=0&&d<DISEASES?diseaseDefs[d].name:"ไม่ทราบอาการ";}
int game_disease_room(int d){return d>=0&&d<DISEASES?diseaseDefs[d].room:2;}
int game_disease_base_time(int d){return d>=0&&d<DISEASES?diseaseDefs[d].baseTime:5;}
int game_disease_reward(int d){return d>=0&&d<DISEASES?diseaseDefs[d].cureFee:100;}
int game_disease_contagious(int d){return d>=0&&d<DISEASES?diseaseDefs[d].contagious:0;}
const char *game_disease_description(int d){return d>=0&&d<DISEASES?diseaseDefs[d].description:"No diagnosis available.";}
const char *game_disease_symptom(int d){return d>=0&&d<DISEASES?diseaseDefs[d].symptom:"Unknown symptom.";}
const char *game_disease_treatment(int d){return d>=0&&d<DISEASES?diseaseDefs[d].treatment:"General treatment";}
const char *game_disease_announcement(int d){return d>=0&&d<DISEASES?diseaseDefs[d].announcement:"ผู้ป่วยมาถึงแล้ว";}
int game_disease_diagnostic_mask(int d){return d>=0&&d<DISEASES?diseaseDefs[d].diagnosticRooms:DIAG_RECEPTION;}
int game_disease_diagnosis_threshold(int d){return d>=0&&d<DISEASES?diseaseDefs[d].diagnosisThreshold:60;}
int game_disease_diagnosis_steps(int d){return d>=0&&d<DISEASES?diseaseDefs[d].diagnosisSteps:1;}
int game_disease_cost(int d){return d>=0&&d<DISEASES?diseaseDefs[d].baseCost:25;}
int game_disease_severity(int d){return d>=0&&d<DISEASES?diseaseDefs[d].severity:1;}
int game_disease_patience_drain(int d){return d>=0&&d<DISEASES?diseaseDefs[d].patienceDrain:1;}
int game_disease_unlocked(int d){
 if(d<0||d>=DISEASES)return 0;
 if((d==DISEASE_MODERATE||d==DISEASE_BOUNCY)&&!(game.researchMask & (1<<0)))return 0;
 if((d==DISEASE_COMPLEX||d==DISEASE_WARD_ONLY)&&!(game.researchMask & (1<<3)))return 0;
 if(d==DISEASE_CRITICAL&&!(game.researchMask & (1<<6)))return 0;
 const DiseaseDef *def=&diseaseDefs[d];int upgrades=game.level[0]+game.level[1]+game.level[2];
 if(game.reputation<def->minReputation||upgrades<def->minUpgradePoints)return 0;
 if((def->diagnosticRooms&DIAG_RECEPTION)&&game_room_count(1)<1)return 0;
 if((def->diagnosticRooms&DIAG_CLINIC)&&game_room_count(2)<1)return 0;
 if((def->diagnosticRooms&DIAG_WARD)&&game_room_count(3)<1)return 0;
 return 1;
}
