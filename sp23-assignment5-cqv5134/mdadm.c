#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <math.h>

#include "mdadm.h"
#include "jbod.h"

// 1 - unmounted
// 0 - mounted
int isMount = 1;

uint32_t build_op(uint32_t BlockID, uint32_t Reserved, uint32_t DiskID, uint32_t Command){
	return Command << 26 | DiskID << 22 | Reserved << 8 | BlockID;
}

int mdadm_mount(void) {
  if (isMount == 1){
  	isMount = 0;
  	
  	// Run JBOD Operation
  	jbod_client_operation(build_op(0,0,0,JBOD_MOUNT) , NULL);
  	return 1;
  }
  return -1;
}

int mdadm_unmount(void) {
  if (isMount == 0){
  	isMount = 1;
  	
  	// Run JBOD Operation
  	jbod_client_operation(build_op(0,0,0,JBOD_UNMOUNT) , NULL);
  	return 1;	
  }
  return -1;
}

int mdadm_read(uint32_t addr, uint32_t len, uint8_t *buf) {

  // Keep track of position in *buf
  int buf_position = 0;
  
  // Save len
  int save_len = len;

  //if unmounted - fail
  if (isMount == 1){
  	return -1;
  }
  //if exceeds length limit - fail
  if (len > 1024){
  	return -1;
  }
  //if address length exceeds limit - fail
  if (addr + len > JBOD_DISK_SIZE * JBOD_NUM_DISKS){
  	return -1;
  }
  //if length is greater than 0 and pointer is null - fail
  if (len > 0 && buf == NULL){
  	return -1;
  }
  
  // calculate position
  int startDisk = floor(addr/JBOD_DISK_SIZE);
  int startIndex = addr % JBOD_BLOCK_SIZE;
  int startBlock = floor((addr - (startDisk * JBOD_DISK_SIZE))/JBOD_BLOCK_SIZE);
  
  // variable declaration, amount of bits to copy when using memcpy
  int bits_to_cpy;
  
  while (len > 0){
	// Seek to disk
	jbod_client_operation(build_op(0, 0, startDisk, JBOD_SEEK_TO_DISK), NULL);

	// Seek to block
	jbod_client_operation(build_op(startBlock, 0, 0, JBOD_SEEK_TO_BLOCK), NULL);
	
	uint8_t t_buff[JBOD_BLOCK_SIZE];
	
	// Read with Cache
	if (cache_enabled() == true) {
		if (cache_lookup(startDisk, startBlock, t_buff) == -1) {
			jbod_client_operation(build_op(0, 0, 0, JBOD_READ_BLOCK), t_buff);
			cache_insert(startDisk, startBlock, t_buff);
		}
	} else {
		jbod_client_operation(build_op(0, 0, 0, JBOD_READ_BLOCK), t_buff);
	}
	// Block Conditions
	if (startIndex + len < JBOD_BLOCK_SIZE){
		
		bits_to_cpy = len;
		
		memcpy(&buf[buf_position], &t_buff[startIndex], bits_to_cpy);
		
		buf_position += bits_to_cpy;
		len -= bits_to_cpy;
		startIndex += len - 1;
		startBlock += 1;
		
	}else{
		bits_to_cpy = (JBOD_BLOCK_SIZE - startIndex);
		
		memcpy(&buf[buf_position], &t_buff[startIndex], bits_to_cpy);
		
		buf_position += bits_to_cpy;
		len -= bits_to_cpy;
		startIndex = 0;
		startBlock += 1;
	}
	// Check if in last block of disk
	if (startBlock >= JBOD_NUM_BLOCKS_PER_DISK){
		startDisk += 1;
		startBlock = 0;
	}	
  }
  return save_len;
}

int mdadm_write(uint32_t addr, uint32_t len, const uint8_t *buf) {
  int save_len = len;
  //if unmounted - fail
  if (isMount == 1){
  	return -1;
  }
  //if exceeds length limit - fail
  if (len > 1024){
  	return -1;
  }
  //if address length exceeds limit - fail
  if (addr + len > JBOD_DISK_SIZE * JBOD_NUM_DISKS){
  	return -1;
  }
  //if length is greater than 0 and pointer is null - fail
  if (len > 0 && buf == NULL){
  	return -1;
  }
  
  // calculate position
  int startDisk = floor(addr/JBOD_DISK_SIZE);
  int startIndex = addr % JBOD_BLOCK_SIZE;
  int startBlock = floor((addr - (startDisk * JBOD_DISK_SIZE))/JBOD_BLOCK_SIZE);
  
  // Variable declaration, bit count to write
  int bits_to_write;
  int buf_position = 0;
  
  while (len > 0){
	// Seek to disk
	jbod_client_operation(build_op(0, 0, startDisk, JBOD_SEEK_TO_DISK), NULL);

	// Seek to block
	jbod_client_operation(build_op(startBlock, 0, 0, JBOD_SEEK_TO_BLOCK), NULL);
	
	uint8_t t_buff[JBOD_BLOCK_SIZE];
	
	//Read with Cache
	if (cache_enabled() == true) {
		if (cache_lookup(startDisk, startBlock, t_buff) == -1) {
			jbod_client_operation(build_op(0, 0, 0, JBOD_READ_BLOCK), t_buff);
			// Seek to block
			jbod_client_operation(build_op(startBlock, 0, 0, JBOD_SEEK_TO_BLOCK), NULL);
			cache_insert(startDisk, startBlock, t_buff);
		}
	} else {
		jbod_client_operation(build_op(0, 0, 0, JBOD_READ_BLOCK), t_buff);
		// Seek to block
		jbod_client_operation(build_op(startBlock, 0, 0, JBOD_SEEK_TO_BLOCK), NULL);
	}
	
	if (startIndex + len < JBOD_BLOCK_SIZE) {

		bits_to_write = len;
		
		memcpy(t_buff+startIndex, buf+buf_position, bits_to_write);
		
		jbod_client_operation(build_op(0, 0, 0, JBOD_WRITE_BLOCK), t_buff);
		
		// Update Cache
		if (cache_enabled() == true) {
			cache_update(startDisk, startBlock, t_buff);
		}
		
		startIndex += len - 1;
		len -= bits_to_write;
		startBlock += 1;
		buf_position += bits_to_write;
		
	} else {
		
		bits_to_write = JBOD_BLOCK_SIZE - startIndex;

		
		memcpy(t_buff+startIndex, buf+buf_position, bits_to_write);
		jbod_client_operation(build_op(0, 0, 0, JBOD_WRITE_BLOCK), t_buff);
		
		// Update Cache
		if (cache_enabled() == true) {
			cache_update(startDisk, startBlock, t_buff);
		}
		
		buf_position += bits_to_write;
		len -= bits_to_write;
		startIndex = 0;
		startBlock += 1;
	}
	
	if (startBlock >= JBOD_NUM_BLOCKS_PER_DISK){
		startDisk += 1;
		startBlock = 0;
	}
  }
  
  return save_len;
}
