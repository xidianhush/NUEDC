#ifndef __SERIAL_H__
#define __SERIAL_H__


void HMI_send_string(char* name, char* showdata);

void HMI_send_number(char* name, int num);

void HMI_send_float(char* name, float num);

void HMI_Wave(char* name, int ch, int val);

void HMI_Wave_Fast(char* name, int ch, int count, int* show_data);

void HMI_Wave_Clear(char* name, int ch);


#endif // __SERIAL_H__