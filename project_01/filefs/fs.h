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
  // is this needed
  char data[BLOCKSIZE];
}block;

typedef struct direntry{
  char name[256];
  int inodenum;
  int parent_direntry;
}direntry;

unsigned char *fs;

superblock* sb;
freelist* fbl;
inode* inodes;
block* data;


// main() functions
void mapfs(int fd);
void unmapfs();
void formatfs();
void loadfs();
void lsfs();
void addfilefs(char* fname);
void removefilefs(char* fname);
void extractfilefs(char* fname);


void display_sb_info();

// free block functions
int find_freeblock();
void display_fbl_info();

// inode functions
int set_inode();
int set_block_pointer(struct inode* inode, int block_pt);
void remove_block_pointers(struct inode *inode);
void display_inodes_info(struct inode* inode);
void print_direntries_in_inode(int nodenum, int depth);
void list_inodes(int inuse);

// direntry functions
int direntry_exists(char* fname, struct inode* inode);
int create_new_direntry(char* fname, int data_block);
void display_direntry_name(int i);
void display_direntry_info(int i);


// data functions
void display_block_info(struct block* data);

#endif
