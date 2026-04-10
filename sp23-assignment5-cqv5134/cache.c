#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "cache.h"

static cache_entry_t *cache = NULL;
static int cache_size = 0;
static int clock = 0;
static int num_queries = 0;
static int num_hits = 0;

int cache_create(int num_entries) {
  if (num_entries < 2 || num_entries > 4096) {
  	return -1;
  }
  
  if (cache == NULL) {
  	cache = malloc(num_entries * sizeof(cache_entry_t));
  	cache_size = num_entries;
  	
  	for (int current = 0; current < num_entries; current ++) {
  		cache[current].valid = false;
  		cache[current].disk_num = 0;
  		cache[current].block_num = 0;
  		cache[current].access_time = 0;
  	}
  	return 1;
  	}
  return -1;
}

int cache_destroy(void) {
  if (cache != NULL) {
  	free(cache);
  	cache = NULL;
  	cache_size = 0;
  	return 1;
  	}
  return -1;
}

int cache_lookup(int disk_num, int block_num, uint8_t *buf) {
  if (buf == NULL || cache == NULL) {
  	return -1;
  }
  if (JBOD_NUM_DISKS < disk_num || JBOD_BLOCK_SIZE < block_num || block_num<0 || disk_num<0) {
  	return -1;
  }
  num_queries ++;
  clock ++;
  for (int current = 0; current < cache_size; current++) {
  	if (cache[current].valid == true && disk_num == cache[current].disk_num && block_num == 
  	cache[current].block_num) {
  		memcpy(buf, cache[current].block, JBOD_BLOCK_SIZE);
  		num_hits ++;
  		cache[current].access_time = clock;
		return 1;
	}
  }
  return -1;
}

void cache_update(int disk_num, int block_num, const uint8_t *buf) {
  clock ++;
  int index;
  for (int current = 0; current < cache_size; current++) {
  	if (cache[current].valid == true && cache[current].disk_num == disk_num && 
  	cache[current].block_num == block_num) {
  		index = current;
  	}
  }
  		
  memcpy(cache[index].block, buf, JBOD_BLOCK_SIZE);
  cache[index].access_time = clock;
}

int cache_insert(int disk_num, int block_num, const uint8_t *buf) {
  if (cache == NULL || buf == NULL) {
  	return -1;
  }
  if (JBOD_NUM_DISKS < disk_num || JBOD_BLOCK_SIZE < block_num || disk_num<0 || block_num<0) {
  	return -1;
  }
  // Returns -1 if there is already an existing entry in the cache
  for (int current = 0; current < cache_size; current++) {
  	if (cache[current].valid == true && cache[current].disk_num == disk_num && 
  	cache[current].block_num == block_num) {
  		return -1;
  	}
  }
  clock ++;
  
  // Inserts block into empty space in cache
  for (int current = 0; current < cache_size; current++) {
  	if (cache[current].valid == false) {
  		cache[current].valid = true;
  		cache[current].disk_num = disk_num;
  		cache[current].block_num = block_num;
  		memcpy(cache[current].block, buf, JBOD_BLOCK_SIZE);
  		cache[current].access_time = clock;
  		return 1;
  	}
  }
  // Finds least used cache index to replace (smallest access time)
  int min_access_time = cache[0].access_time;
  int min_access_time_index = 0;
  for (int current = 0; current < cache_size; current++) {
  	if (cache[current].access_time < min_access_time) {
  		min_access_time = cache[current].access_time;
  		min_access_time_index = current;
  	}
  }
  
  cache[min_access_time_index].disk_num = disk_num;
  cache[min_access_time_index].block_num = block_num;
  memcpy(cache[min_access_time_index].block, buf, JBOD_BLOCK_SIZE);
  cache[min_access_time_index].access_time = clock;
  return 1;
}

bool cache_enabled(void) {
  if (cache != NULL) {
  	return true;
  }
  return false;
}

void cache_print_hit_rate(void) {
  fprintf(stderr, "Hit rate: %5.1f%%\n", 100 * (float) num_hits / num_queries);
}
