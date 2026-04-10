#include "student.h"

int largest(int array[], int length) {
  int i=1;
  int current = array[i-1];
  while (i<=length){
  if (current < array[i-1]){
  current = array[i-1];}
  i++;}
  return current;
}

int sum(int array[], int length) {
  int total=0;
  int i=1;
  while (i<=length){
  total = total + array[i-1];
  i++;}
  return total;
}

void swap(int *a, int *b) {
  int temp = *a;
  *a = *b;
  *b = temp;
}

void rotate(int *a, int *b, int *c) {
  int temp = *c;
  *c = *b;
  *b = *a;
  *a = temp;
}

void sort(int array[], int length) {
  int i=1;
  int j;
  int current;
  for (j=1; j<length; j++){
  i = 1;
  while (i<length){
  if (array[i-1]> array[i]){
  current = array[i-1];
  array[i-1] = array[i];
  array[i] = current;
  i++;}
  else{
  i++;}}}
}

void double_primes(int array[], int length) {
  int j=1;
  int k;
  for (j=1; j<=length; j++){
  k = 2;
  while (array[j]%k != 0){
  k++;}
  if (array[j] == k){
  array[j] = array[j] *2;}}
}

void negate_armstrongs(int array[], int length) {
  int i;
  int count;
  int temp;
  int temp2;
  int digit;
  int numpower;
  int power;
  int armstrong;
  
  for (i=1; i<=length; i++){
  temp = array[i-1];
  temp2 = array[i-1];
  count = 0;
  power = 0;
  armstrong = 0;
  if (temp > 0){
  while (temp != 0){
  temp = temp/10;
  count++;}
  while (temp2 != 0){
  digit = temp2%10; //last digit
  if (count >=2){
  numpower = digit;
  for (power=2; power<=count; power++){
  numpower = numpower * digit;}
  armstrong = armstrong + numpower;}
  else{
  array[i-1] = array[i-1]*-1;}
  temp2 = temp2 / 10;}
  if (armstrong == array[i-1]){
  array[i-1] = array[i-1]*-1;}}}}
