#ifndef __FS_H__
#define __FS_H__
#include <sys/mman.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>


#define FSSIZE 10000000
#define NUMINODES 100
#define NUMBLOCKS 100
#define BLOCKSIZE 512
#define DATASIZE 9958384
#define FILE 1
#define DIR 0

typedef struct superblock{
  int freelistsize;
  int inodesize;
  int numinodes;
  int blocksize;
}superblock;

typedef struct freelist{
  unsigned char bitmap[DATASIZE/512];
}freelist;

typedef struct inode{
  int inuse;
  int fsize;
  int type;
  int block[NUMBLOCKS]; //missing the single indirect
  int indirect_block;
}inode;

typedef struct indirect_block {
  int blocks[128];
}indirect_block;

typedef struct block{
  unsigned char data[BLOCKSIZE];
}block;

typedef struct direntry{
  char name[256];
  int inodenum;
}direntry;

unsigned char *fs;

struct superblock* sb;
struct freelist* fbl;
struct inode* inodes;
struct block* data;

void mapfs(int fd);
void unmapfs();
void formatfs();
void loadfs();
void lsfs();
void addfilefs(char* fname);
void removefilefs(char* fname);
void extractfilefs(char* fname);


void display_sb_info();
void display_fbl_info();
void display_inodes_info(struct inode* inode);
void display_direntry_info(int i);
void display_block_info(struct block* data);

int find_freeblock();
int set_inode();
int set_direct_block_pointer(struct inode* inode, int block_pt);
int set_indirect_block_pointer(int freeblock);
void remove_direct_block_pointer(struct inode* inode);
void remove_indirect_block_pointer(struct indirect_block * block);


int direntry_exists(char* fname, struct inode* inode);
int create_new_direntry(char* fname, int data_block);


#endif
