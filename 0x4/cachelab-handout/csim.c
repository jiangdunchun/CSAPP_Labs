#define _GNU_SOURCE 
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <stdint.h> 
#include <inttypes.h>
#include "cachelab.h"

bool arg_v = false;
int arg_s = -1, arg_E = -1, arg_b = -1;
char *arg_t = NULL;
bool parseArgs(int argc, char *argv[]) {
  char *last_arg = NULL;
  int i = 0;
  while (i++ < (argc-1)) {
    if ('-' == argv[i][0]) {
      if (0 == strcmp(argv[i], "-h")) {
        printf("./csim [-hv] -s <s> -E <E> -b <b> -t <tracefile>\n");
        return true;
      }
      else if (0 == strcmp(argv[i], "-v")) {
        arg_v = true;
      }
      else {
        last_arg = argv[i];
      }
    }
    else {
      if (0 == strcmp(last_arg, "-s"))  arg_s = atoi(argv[i]);
      else if (0 == strcmp(last_arg, "-E")) arg_E = atoi(argv[i]);
      else if (0 == strcmp(last_arg, "-b")) arg_b = atoi(argv[i]);
      else if (0 == strcmp(last_arg, "-t")) arg_t = argv[i];
      else return false;
      last_arg = NULL;
    }
  }
  if (-1 == arg_s || -1 == arg_E  || -1 == arg_b || NULL == arg_t) return false;

  //printf("======run csim with (%d, %d, %d, %d, %s)======\n", arg_v, arg_s, arg_E, arg_b, arg_t);
  return true;
}

struct CacheLine {
  bool valid;
  uint64_t flag;
  uint64_t time;
};
struct CacheLine *cache_buffer = NULL;
bool createCache() {
  int cache_size = (1<<arg_s) * arg_E * sizeof(struct CacheLine);
  cache_buffer = malloc(cache_size);
  if (NULL == cache_buffer) return false;
  memset(cache_buffer, 0, cache_size);

  return true;
}

struct AddressInfo{
  uint64_t memory_flag;
  uint64_t group_index;
  uint64_t block_offset;
};
struct AddressInfo getAddressInfo(uint64_t address) {
  struct AddressInfo res;

  size_t bit_i = 0;

  res.block_offset = 0;
  while (bit_i < arg_b) {
    res.block_offset |= address & (1ULL<<bit_i);
    bit_i++;
  }

  res.group_index = 0;
  while (bit_i < (arg_b + arg_s)) {
    res.group_index |= address & (1ULL<<bit_i);
    bit_i++;
  }
  res.group_index = res.group_index>>arg_b;

  res.memory_flag = 0;
  while (bit_i < 64) {
    res.memory_flag |= address & (1ULL<<bit_i);
    bit_i++;
  }
  res.memory_flag = res.memory_flag>>(arg_b + arg_s);

  printf(" (0x%lx, 0x%lx, 0x%lx)", res.memory_flag, res.group_index, res.block_offset);
  return res;
}

struct VisitInfo{
  int hit;
  int miss;
  int eviction;
};
struct VisitInfo visitMemory(uint64_t address, uint64_t time) {
  struct VisitInfo res = {0, 0, 0};

  struct AddressInfo address_info = getAddressInfo(address);

  struct CacheLine *cache_group = cache_buffer + address_info.group_index * arg_E;

  size_t line_i = 0;
  while (line_i < arg_E) {
    struct CacheLine *cache_line = cache_group + line_i;
    if (address_info.memory_flag == cache_line->flag && cache_line->valid) {
      cache_line->time = time;
      res.hit = 1;
      break;
    }
    line_i++;
  }

  if (1 != res.hit) { // not hit
    res.miss = 1;

    line_i = 0;
    size_t eviction_line = arg_E;
    while (line_i < arg_E) {
      struct CacheLine *cache_line = cache_group + line_i;
      if (!cache_line->valid) {
        eviction_line = line_i;
        break;
      }
      line_i++;
    }

    if (eviction_line == arg_E) { // no cache line empty, use LRU(Least Recently Used) to evict
      res.eviction = 1;

      uint64_t time_min = time;
      line_i = 0;
      while (line_i < arg_E) {
        struct CacheLine *cache_line = cache_group + line_i;
        if (cache_line->time < time_min) {
          time_min = cache_line->time;
          eviction_line = line_i;
        }
        line_i++;
      }
    }

    struct CacheLine *cache_line = cache_group + eviction_line;
    cache_line->valid = true;
    cache_line->flag = address_info.memory_flag;
    cache_line->time = time;
  }
  
  return res;
}

int main(int argc, char *argv[]) {
  if (!parseArgs(argc, argv)) {
    printf("args error(-h for help)\n");
    return -1;
  }

  if (!createCache()) {
    printf("create cache failed\n");
    return -2;
  }

  FILE *file = fopen(arg_t, "r");
  if (file == NULL) {
      printf("open %s failed\n", arg_t);
      return -3;
  }

  int hits = 0, misses = 0, evictions = 0;

  uint64_t time_now = 1;

  char *line = NULL;
  size_t line_len = 0;
  ssize_t line_read;
  while ((line_read = getline(&line, &line_len, file)) != -1) {  
    if (line_read > 0 && line[line_read-1] == '\n') {
        line[line_read-1] = '\0';
    }
    if (' ' != line[0]) continue; // ignore all instruction cache accesses

    char operation;
    uint64_t address;
    int size;
    if (3 != sscanf(line, " %c %lx,%d", &operation, &address, &size)) {
      printf("read line failed:%s\n", line);
      return -4;
    }
    //printf("======read line %s as (%c, 0x%lx, %d)======\n", line, operation, address, size);

    if (arg_v) printf("%s", line+1);
    
    struct VisitInfo visit_info = visitMemory(address, time_now);
    hits += visit_info.hit;
    misses += visit_info.miss;
    evictions += visit_info.eviction;
    if (arg_v) {
      if (1 == visit_info.miss) printf(" miss");
      if (1 == visit_info.eviction) printf(" eviction");
      if (1 == visit_info.hit) printf(" hit");
    }

    if ('M' == operation) { // visit the memory twice for operation 'M'
      struct VisitInfo visit_info = visitMemory(address, time_now);
      hits += visit_info.hit;
      misses += visit_info.miss;
      evictions += visit_info.eviction;
      if (arg_v) {
        if (1 == visit_info.miss) printf(" miss");
        if (1 == visit_info.eviction) printf(" eviction");
        if (1 == visit_info.hit) printf(" hit");
      }
    }

    if (arg_v) printf("\n");
    time_now++;
  }
  free(line);
  fclose(file);

  printSummary(hits, misses, evictions);
  return 0;
}

