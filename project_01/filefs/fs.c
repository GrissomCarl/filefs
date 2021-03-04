#include "fs.h"

void mapfs(int fd){
  if ((fs = mmap(NULL, FSSIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0)) == NULL){
      perror("mmap failed");
      exit(EXIT_FAILURE);
  }
}


void unmapfs(){
  munmap(fs, FSSIZE);
}


void formatfs(){
  sb = fs;
  fbl = fs + sizeof(superblock);
  inodes = (char *)fbl + sizeof(freelist);
  data = (char *)inodes + (sizeof(inodes) * sb->numinodes);

  // write the superblock  
  sb->freelistsize = sizeof(freelist);
  sb->inodesize = sizeof(inode);
  sb->numinodes = NUMINODES;
  sb->blocksize = BLOCKSIZE;
  
  // mark root block as inuse
  fbl->bitmap[0] = '1';

  // write root direntry
  struct direntry* root = data[0].data;
  root->inodenum = 0;
  root->name[0] = ('\0');
  
  // write the root inode
  inodes[0].inuse = 1;
  inodes[0].fsize = sizeof(direntry);
  inodes[0].type = DIR;
  inodes[0].block[0] = 0;
}


void loadfs(){
  sb = fs;
  fbl = fs + sizeof(superblock);
  inodes = (char *)fbl + sizeof(freelist);
  data = (char *)inodes + (sizeof(inodes) * sb->numinodes);
}


void lsfs(){
  if (1){

  }

  
}

void addfilefs(char* fname){
  printf("fname: %s\n", fname);
  printf("%p\n", &fname);
  int fd;
  char *path = malloc(sizeof(char) * (strlen(fname)+1));
  strcpy(path, fname);
  printf("path: %s\n", fname);
  printf("%p\n", &path);
  char* token = strtok(path, "/"); // parsed file path
  printf("token: %s\n", token);
  printf("%p\n", &token);
  int current_inode = 0;
  int data_block = 0;  


  printf("fname: %s\n", fname);
  // parse path name 
  while(token) {

    // see if direntry exists for token'
    //printf("fname: %s\n", fname);
    //printf("parsing path: %s\n", token);
    
    data_block = direntry_exists(token, &inodes[current_inode]);
    //printf("data_block: %d\n", data_block); 
    if (0 <= data_block) {
      direntry* temp = &data[data_block];
      current_inode = ((direntry *)&data[data_block])->inodenum;
      //printf("data_block: %d\n", data_block);
    } 
    else {
      //printf("did not find direentry\n");
      data_block = find_freeblock();
      
      //printf("data_block: %d\n", data_block);
      
      set_block_pointer(&inodes[current_inode], data_block);

      //printf("block pointer set\n");
      
      current_inode = create_new_direntry(token, data_block);
      //printf("direntry created\n");
      inodes[current_inode].inuse = 1;
      //printf("inode %d inuse\n", current_inode);
    }
    token = strtok(NULL, "/");
  }
  
  printf("path: %s\n", path); 

  printf("fname: %s\n", fname); 
  printf("token : %s\n", token); 

  fd = open(fname, O_RDONLY);
  printf("file open fd: %d\n", fd);

  if (0 > fd) {
    perror("file open fail");
    exit(EXIT_FAILURE);
  } 
  printf("file open fd: %d\n", fd);
  
  data_block = find_freeblock();
  inodes[current_inode].type = FILE;

  while(0 < read(fd, data[data_block].data, BLOCKSIZE)){
    printf("setting block pointer");
    set_block_pointer(&inodes[current_inode], data_block);
    printf("finding new free block");
    data_block = find_freeblock();
  }
  close(fd);
  free(path);
}


int create_new_direntry(char* fname, int data_block) {
  int inode = set_inode();
  struct direntry* temp = data[data_block].data;
  temp->inodenum = inode;
  strcpy(temp->name, fname);
  return inode;
}


void removefilefs(char* fname){

}


void extractfilefs(char* fname){

}


int direntry_exists(char* fname, struct inode* inode){
  int entry_found = -1;
  printf("looking for %s\n", fname);
  for (int i = 0; i < NUMBLOCKS; i++){
    direntry* temp = &data[inode->block[i]];
    //display_direntry_info(inode->block[i]);
    //printf("%s\n", temp->name);
    if (strcmp(fname, temp->name) == 0){
      printf("match\n");
      entry_found = i;
      break;
    }
  }
  return entry_found;
}


int find_freeblock(){
  int freeblock = -1;
  for (int i = 1; i < sizeof(freelist); i++){
    if (fbl->bitmap[i] == 0){
      fbl->bitmap[i] = '1';
      freeblock = i;
      break;
    }
  }
  return freeblock;
}

int set_inode(){
  int free_inode = -1; 
  for (int i = 0; i < sb->numinodes; i++){
    if (inodes[i].inuse == 0) {
      inodes[i].inuse = 1;
      free_inode = i;
      break;
    }
  }
  return free_inode;
}

int set_block_pointer(struct inode* inode, int block_pt){
  //printf("setting block pointer");
  int block_ptr_set = -1;
  for (int i = 0; i < NUMBLOCKS; i++){
    //printf("inode block %d: %d\n", i, inode->block[i] );  
    if (inode->block[i] == 0){
      inode->block[i] = block_pt;
      block_ptr_set = i;
      break;
    }
  }
  if (block_ptr_set == -1) {
    if (inode->indirect_block == 0) {
      inode->indirect_block = find_freeblock();
    }
    indirect_block *temp = data[inode->indirect_block].data;
    for (int i = 0; i < 128; i++) {
      if (temp->blocks[i] == 0) {
        temp->blocks[i] = block_pt;
        block_ptr_set = NUMBLOCKS + i;
        break;
      }
    }
  }
  return block_ptr_set;
}


void display_sb_info() {
  printf("Superblock info:\n");
  printf("\tfreelist size: %d\n", sb->freelistsize);
  printf("\tinodes size: %d\n", sb->inodesize);
  printf("\tnumber of inodes: %d\n", sb->numinodes);
  printf("\tblock size: %d\n\n", sb->blocksize);
}

void display_fbl_info(){
  printf("free block list: ");
  for (int i = 0; i < sizeof(fbl->bitmap); i++){
    printf("%c", fbl->bitmap[i]);
  }
  printf("\n\n");
}
 
void display_inodes_info(struct inode* inode){
  printf("inode info:\n");
  printf("\tinuse: %d\n", inode->inuse);
  printf("\tfile size: %d\n", inode->fsize);
  printf("\ttype: %d\n", inode->type);
  printf("\tblock list: ");
  for (int i = 0; i < NUMBLOCKS; i++){
    printf("%d", inode->block[i]);
  }
  printf("\n\tindirect block: %d\n", inode->indirect_block);
}

void display_direntry_info(int i){
  struct direntry* temp = &data[i];
  printf("%d\t%s\n", temp->inodenum, temp->name);  
}

void display_block_info(struct block* data){
  printf("block data:\n");
  printf("%s", data);
  
} 