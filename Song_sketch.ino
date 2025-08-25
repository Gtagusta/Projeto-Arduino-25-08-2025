#include <LiquidCrystal.h>

//Tone Notes
#define NOTE_C1  33
#define NOTE_CS1 35
#define NOTE_D1  37
#define NOTE_DS1 39
#define NOTE_E1  41
#define NOTE_F1  44
#define NOTE_FS1 46
#define NOTE_G1  49
#define NOTE_GS1 52
#define NOTE_A1  55
#define NOTE_AS1 58
#define NOTE_B1  62

//Arduino Pins
#define BUZZER_PIN 3
#define KB_CLOCK_PIN A1
#define KB_DATA_PIN A0

#define LCD_RS_PIN 7
#define LCD_ENABLE_PIN 8
#define LCD_D4_PIN 10
#define LCD_D5_PIN 11
#define LCD_D6_PIN 12
#define LCD_D7_PIN 13

//LCD Info
#define LCD_LENGTH 16
#define LCD_HEIGHT 2

//Melody Info
#define MEL_ROWS  25
#define MEL_COLUMNS 4
#define MEL_MAX_SIZE (MEL_ROWS*MEL_COLUMNS)

//LCD Initialization
LiquidCrystal lcd(LCD_RS_PIN,LCD_ENABLE_PIN,LCD_D4_PIN,LCD_D5_PIN,LCD_D6_PIN,LCD_D7_PIN);

//Buzzer Notes
uint8_t current_octave = 1;

uint8_t notes_values[] = {
  0, NOTE_C1, NOTE_CS1, NOTE_D1, NOTE_DS1, NOTE_E1, NOTE_F1, NOTE_FS1, NOTE_G1, NOTE_GS1, NOTE_A1, NOTE_AS1, NOTE_B1
  };

char notes_names[][4] = { 
  "-","C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
  };

//Keyboard-READ Function
uint8_t keyboard_get(uint8_t clock_pin, uint8_t data_pin){
  uint8_t output = 0;
  for(uint8_t i=0; i<11; i++){
    while(digitalRead(clock_pin));
    if((i>0)&&(i<9)){
      output += digitalRead(data_pin) << (i-1);
    }
    while(!digitalRead(clock_pin));
  }
  return output;
}

//Keyboard-WRITE Functions 
uint8_t key_functions[] = {
  0,0,0,0,22,20,21,0,0,0,0,0,0,0,0,0,
  0,1,0,0,0,0,0,0,0,0,0,5,3,4,0,0,
  0,0,0,7,6,0,0,0,0,2,0,8,0,9,0,0,
  0,0,0,0,0,0,0,0,0,0,0,10,0,0,0,0,
  0,0,12,11,13,0,0,0,0,0,0,14,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,27,0,0,0,0,26,0,0,0,0,
  0,0,24,0,25,23,100,0,0,0,0,0,0,0,0,0,
  0,0,0,0
};

uint8_t keys_for_execution[12] = { 0 };

uint8_t tones_to_play[12] = { 0 };
uint16_t tones_order[12] = { 0 };
uint16_t current_order = 0;

uint8_t melody_notes[MEL_ROWS][MEL_COLUMNS] = { 0 };
uint8_t melody_octaves[MEL_ROWS][MEL_COLUMNS] = { 0 };

uint8_t recording = 0, rec_end_row=0, rec_end_column=0, rec_current_row = 0, rec_current_column = 0 , skip_row = 0, current_speed = 1, notes_left = MEL_MAX_SIZE; 
uint8_t playing = 0, paused = 0, play_row = 0, play_column = 0;
uint32_t next_tick = 0;

void execute(uint8_t current_task, uint8_t lift){
  if((playing)&&(current_task<=14)){
    return;
  } else if(current_task<=2){  // Octave Control
    if(!lift){
      if(!(current_task-1)){
      current_octave+=8*(!(current_octave-1))-1; //decrease octave
      } else { 
      current_octave=(current_octave%8)+1; //increase octave
      }
      
      if(!recording){
        tone_play(BUZZER_PIN);
        return;
      }
      lcd_main();
    }
  } else if(current_task<=14){  //piano keys
    current_task -= 2;
    if(!lift){
      if(recording){
        record_tone(BUZZER_PIN, current_task);
        return;
      }
      tone_add(current_task);   
    } else {
      tone_remove(current_task);
      if(recording){
        return;
      }
    }
    tone_play(BUZZER_PIN);

  } else if(current_task==20){
      if(!lift){
        playing=0;
        skip_row=0;
        recording = !recording;
        noTone(BUZZER_PIN);
        lcd_main();
      }
  } else if(current_task==21){
    if(!lift){
      if(!playing){
        recording = 0;
        playing = 1;
        paused = 0;
        play_row = 0; 
        play_column = 0;
      } else if(notes_left==MEL_MAX_SIZE){
        playing = 0;
      } else {
        paused = !paused;
      }
      lcd_main();
    }

  } else if(current_task==22){
      if((!lift)&&((recording)||(playing))){
        current_speed *= 2;
        if(current_speed>4){
          current_speed = 1;
        }
        lcd_main();
      }
  }else if(current_task<=26){
      if(!lift){
        if(recording){
          keypad(current_task);
          skip_row=0;
          lcd_main();
        }
      }
  }else if(current_task==27){
    if(!lift){
      if(recording){
        skip_row=0;
        record_remove(BUZZER_PIN);
        lcd_main();
      }
    }
  }else if(current_task==100){
    if(!lift){
      skip_row=0;
      recording = 0;
      playing = 0;
      paused = 0;
      noTone(BUZZER_PIN);
      tone_play(BUZZER_PIN);
      lcd_main();
    }
  }
}

void record_tone(uint8_t buzz_pin, uint8_t current_task){

  if(rec_current_row>rec_end_row){
    rec_end_row = rec_current_row;
    rec_end_column = rec_current_column;
  } else if (rec_current_row==rec_end_row){
    if(rec_current_column>rec_end_column){
      rec_end_column = rec_current_column;
    }
  }

  notes_left = MEL_MAX_SIZE-((rec_end_row*MEL_COLUMNS)+rec_end_column+1);

  if(skip_row){
    rec_current_column = 0;
    rec_current_row++;
  }

  melody_notes[rec_current_row][rec_current_column] = current_task;
  melody_octaves[rec_current_row][rec_current_column] = current_octave;
  
  if(notes_left){
    if(rec_current_column==(MEL_COLUMNS-1)){
      skip_row=1;
    } else {
    rec_current_column++;
    skip_row=0;
    }
  }

  uint16_t tom = notes_values[current_task]*(1 << (current_octave-1));
  uint16_t duration = 1000/current_speed; 
  tone(buzz_pin,tom,duration);
  lcd_main();
}

void record_remove(uint8_t buzz_pin){
  noTone(buzz_pin);
  while(1){
    if(melody_notes[rec_current_row][rec_current_column]){
      if((!rec_current_row)&&(!rec_current_column)){
        notes_left--;
      }
      melody_notes[rec_current_row][rec_current_column] = 0;
      melody_octaves[rec_current_row][rec_current_column] = 0;
      while((rec_current_row==rec_end_row)&&((rec_current_column==rec_end_column))){
        notes_left++;
        if(rec_end_column){
          rec_end_column--;
          rec_current_column--;
        } else if (rec_end_row){
          rec_end_row--;
          rec_current_row--;
          rec_end_column=MEL_COLUMNS-1;
          rec_current_column=MEL_COLUMNS-1;
        } 
        if((melody_notes[rec_current_row][rec_current_column])||((!rec_end_row)&&(!rec_end_column))){
          break;
        }
      }
      if(((!rec_current_row)&&(!rec_current_column))&&(!melody_notes[rec_current_row][rec_current_column])){
        notes_left++;
      }
      return;

    } else if(!rec_current_column) {
      if(rec_current_row){
        rec_current_row--;
        rec_current_column=MEL_COLUMNS-1;
      } else {
        return;
      }
    } else {
    rec_current_column--;
    }
  }
}

void keypad(uint8_t current_task){
  if(current_task == 23){
    rec_current_row+=MEL_ROWS*(!rec_current_row)-1;
  } else if(current_task == 24){
    ++rec_current_row%=MEL_ROWS; 
  }else if(current_task == 25){
    ++rec_current_column%=MEL_COLUMNS;
    if(!rec_current_column){
      ++rec_current_row%=MEL_ROWS; 
    }
  }else if(current_task == 26){
    rec_current_column+=MEL_COLUMNS*(!rec_current_column)-1;
    if(rec_current_column==(MEL_COLUMNS)-1){
      rec_current_row+=MEL_ROWS*(!rec_current_row)-1;
    }
  }
}

void tone_add(uint8_t current_task){
  current_task = notes_values[current_task];

  int8_t first_empty_index = -1;
  uint8_t size = sizeof(tones_to_play)/sizeof(tones_to_play[0]);

  for(uint8_t i=0; i<size; i++){
    if(tones_to_play[i]==current_task){
      return;
    }
    if((first_empty_index<0)&&(!tones_to_play[i])){
      first_empty_index = i;
    }
  }

  tones_to_play[first_empty_index] = current_task;
  tones_order[first_empty_index] = ++current_order;
}


void tone_remove(uint8_t current_task){
  current_task = notes_values[current_task];

  uint8_t size = sizeof(tones_to_play)/sizeof(tones_to_play[0]);

  for(uint8_t i=0; i<size; i++){
      if(tones_to_play[i]==current_task){
        tones_to_play[i] = 0;
        tones_order[i] = 0;
        return;
    }
  } 
}


void tone_play(uint8_t buzz_pin){
  uint16_t maior = 0;
  uint8_t maior_ind = 0;
  uint16_t size = sizeof(tones_order)/sizeof(tones_order[0]);

  for(uint8_t i=0; i<size; i++){
    if(tones_order[i]>maior){
      maior = tones_order[i];
      maior_ind = i;
    }
    if(tones_order[i]==current_order){
      break;
    }
  }
  
  if(tones_order[maior_ind]){
    uint16_t tom = tones_to_play[maior_ind]*(1 << (current_octave-1));
    tone(buzz_pin, tom);
    lcd_main();
    return;
  }
  current_order=0;
  noTone(buzz_pin);
  lcd_main();
}

//LCD-Display Functions
void lcd_main(){
  lcd.noBlink();
  lcd.clear();
  lcd.setCursor(0,0);

  if(playing){
    if(notes_left==MEL_MAX_SIZE){
      lcd.print(" - Empty   -  ");
    } else if(paused){
      lcd.print(" - Paused  -  ");
    } else {
      lcd.print(" - Playing -  ");
    }
    
    uint8_t current_size = MEL_MAX_SIZE-notes_left+1; //actual song size
    current_size -= (play_row*MEL_COLUMNS)+play_column; //how many left on the song
    lcd.setCursor(0,1);
    lcd.print("SPD.");
    lcd.print(current_speed);
    lcd.print("x");
    lcd.print("  ");

    if(current_size<100){
      lcd.print("0");
    } 

    if(current_size<10){
      lcd.print("0");
    }
    lcd.print(current_size);
    lcd.print(" left");
    return;
  }
  
  if(recording){
    for(uint8_t i = 0; (i*4)<LCD_LENGTH; i++){
      lcd.setCursor(i*4,0);
      lcd.print(notes_names[melody_notes[rec_current_row][i]]);
      if(melody_octaves[rec_current_row][i]){
        lcd.print(melody_octaves[rec_current_row][i]);
      } else {
        lcd.print(" ");
      }
    }

    lcd.setCursor(0,1);

    lcd.print("OCT.");
    lcd.print(current_octave);

    lcd.setCursor(5,1);
    lcd.print("#");

    lcd.print("SPD.");
    lcd.print(current_speed);
    lcd.print("x");

    lcd.setCursor(12,1);
    lcd.print("#");

    if(rec_current_row<9){
      lcd.setCursor(15,1);
    } else {
      lcd.setCursor(14,1);
    }
    lcd.print((rec_current_row+1));
    
    lcd.setCursor((rec_current_column*4),0);
    lcd.blink();
    return;
  }

  if(current_order){
    
  lcd.print(" - playing -  ");
  } else {
  lcd.print(" - standby -  ");
  }

  lcd.setCursor(0,1);
  lcd.print("  octavo: ");
  lcd.print((current_octave));
}

//SETUP Function
void setup() {
  //Keyboard Setup
  pinMode(KB_CLOCK_PIN,INPUT);
  pinMode(KB_DATA_PIN,INPUT);

  pinMode(BUZZER_PIN,OUTPUT); //Buzzer Setup
  
  //LCD Setup
  lcd.begin(LCD_LENGTH,LCD_HEIGHT);
  lcd_main();

  Serial.begin(9600); //Serial Setup
} 


//LOOP Function
void loop() {
  if(!digitalRead(KB_CLOCK_PIN)){
    uint8_t key_lift = 0;

    uint8_t keyboard_output = keyboard_get(KB_CLOCK_PIN, KB_DATA_PIN);
    

    if(keyboard_output==0xE0){
      keyboard_output = keyboard_get(KB_CLOCK_PIN, KB_DATA_PIN);
    }

    if(keyboard_output==0xF0){
      keyboard_output = keyboard_get(KB_CLOCK_PIN, KB_DATA_PIN);
      key_lift = 1;
    }

    if(keyboard_output>0x83){
      keyboard_output = 0x83;
    }

    uint8_t current_key_function = key_functions[keyboard_output];
    uint8_t size = sizeof(keys_for_execution)/sizeof(keys_for_execution[0]);
    int8_t first_empty_index = -1;

    if((!key_lift)&&(current_key_function)){
      for(uint8_t i = 0; i<size; i++){
        if(keys_for_execution[i]==current_key_function){
          first_empty_index=-1;
          break;

        } else if((first_empty_index<0)&&(!keys_for_execution[i])){
          first_empty_index=i;
        }
      }

      if(first_empty_index>=0){
        keys_for_execution[first_empty_index]=current_key_function;
        execute(current_key_function,key_lift);
      }

    } else if((key_lift)&&(current_key_function)){
      for(uint8_t i = 0; i<size; i++){
        if(keys_for_execution[i]==current_key_function){
          keys_for_execution[i]=0;
          execute(current_key_function,key_lift);
          break;
        } 
      }
    }

    Serial.println(keyboard_output,HEX);
  }

  if((playing)&&(!paused)){
    uint32_t duration = 1000/current_speed; 
    uint32_t atual = millis();
    if(atual>=next_tick){
      uint16_t tom = notes_values[melody_notes[play_row][play_column]]*(1 << (melody_octaves[play_row][play_column]-1));
      next_tick = atual + duration;
      if(tom){
        tone(BUZZER_PIN,tom);
      } else {
        noTone(BUZZER_PIN);
      }
      play_column++;
      if(play_column==MEL_COLUMNS){
        play_column = 0;
        play_row++;
        if(play_row==MEL_ROWS){
          play_row=0;
        }
      }
      uint8_t song_size = MEL_MAX_SIZE-notes_left;
      uint8_t current_size = (play_row*MEL_COLUMNS)+play_column+1;
      lcd_main();
      if(current_size>song_size){
        play_column = 0, play_row = 0;
      }
    }
    } else if ((playing)&&(paused)){
    noTone(BUZZER_PIN);
    }
}
