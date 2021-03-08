#include "fs.h"

void mapfs(int fd)
{
  if ((fs = mmap(NULL, FSSIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0)) == NULL)
  {
    perror("mmap failed");
    exit(EXIT_FAILURE);
  }
}

void unmapfs()
{
  munmap(fs, FSSIZE);
}

void formatfs()
{
  sb = fs;
  fbl = fs + sizeof(superblock);
  inodes = (char *)fbl + sizeof(freelist);
  data = (char *)inodes + (sizeof(struct inode) * NUMINODES);

  // write the superblock
  sb->freelistsize = sizeof(freelist);
  sb->inodesize = sizeof(inode);
  sb->numinodes = NUMINODES;
  sb->blocksize = BLOCKSIZE;

  // mark root block as inuse
  fbl->bitmap[0] = '1';

  // write root direntry
  struct direntry *root = data[0].data;
  root->inodenum = 0;
  root->name[0] = ('\0');

  // write the root inode
  inodes[0].inuse = 1;
  inodes[0].fsize = sizeof(direntry);
}

void loadfs()
{
  sb = fs;
  fbl = fs + sizeof(superblock);
  inodes = (char *)fbl + sizeof(freelist);
  data = (char *)inodes + (sizeof(inode) * sb->numinodes);
}

void lsfs()
{
  int current_node = 0;
  printf("/\n");
  print_direntries_in_inode(current_node, 1);
}

void addfilefs(char *fname)
{
  //create direntry for for fname 
    // find free block for direntry
    //parse fname as path
      //if direntry exists for path token
        //inode pointer = path token direntry
        //
      //else
        //create a direntry
          // find free block for direntry
          // finde free inode to point direntry to
          // write direntry (name, inode)
          // inode inuse
        //next inode = path token direntry.inodenum

  //write file to file system
    // mark inode type as file
    // open file 

    // while file has data
      // find free block for data block
      // read file into data block  
      // set inode block pointer to data block 

}

void removefilefs(char *fname)
{

}

void extractfilefs(char *fname)
{

}

void display_sb_info()
{
  printf("Superblock info:\n");
  printf("\tfreelist size: %d\n", sb->freelistsize);
  printf("\tinodes size: %d\n", sb->inodesize);
  printf("\tnumber of inodes: %d\n", sb->numinodes);
  printf("\tblock size: %d\n\n", sb->blocksize);
}

//free block functions
int find_freeblock()
{
  int freeblock = -1;
  for (int i = 1; i < sizeof(freelist); i++)
  {
    if (fbl->bitmap[i] == 0)
    {
      fbl->bitmap[i] = '1';
      freeblock = i;
      break;
    }
  }
  return freeblock;
}

void display_fbl_info()
{
  printf("free block list: ");
  for (int i = 0; i < sizeof(fbl->bitmap); i++)
  {
    printf("%c", fbl->bitmap[i]);
  }
  printf("\n\n");
}

// inode functions
int set_inode()
{
  int free_inode = -1;
  for (int i = 0; i < sb->numinodes; i++)
  {
    if (inodes[i].inuse == 0)
    {
      inodes[i].inuse = 1;
      free_inode = i;
      break;
    }
  }
  return free_inode;
}

int set_block_pointer(struct inode *inode, int block_pt)
{
  //printf("setting block pointer");
  int block_ptr_set = -1;
  for (int i = 0; i < NUMBLOCKS; i++)
  {
    //printf("inode block %d: %d\n", i, inode->block[i] );
    if (inode->block[i] == 0)
    {
      inode->block[i] = block_pt;
      block_ptr_set = i;
      break;
    }
  }
  if (block_ptr_set == -1)
  {
    if (inode->indirect_block == 0)
    {
      inode->indirect_block = find_freeblock();
    }
    indirect_block *temp = data[inode->indirect_block].data;
    for (int i = 0; i < 128; i++)
    {
      if (temp->blocks[i] == 0)
      {
        temp->blocks[i] = block_pt;
        block_ptr_set = NUMBLOCKS + i;
        break;
      }
    }
  }
  return block_ptr_set;
}

void remove_block_pointers(struct inode *inode)
{
  for (int i = 0; i < NUMBLOCKS; i++) {
    inode->block[i] = 0;
  }
  inode->indirect_block = 0;
}

void display_inodes_info(struct inode *inode)
{
  printf("inode info:\n");
  printf("\tinuse: %d\n", inode->inuse);
  printf("\tfile size: %d\n", inode->fsize);
  printf("\ttype: %d\n", inode->type);
  printf("\tblock list: ");
  for (int i = 0; i < NUMBLOCKS; i++)
  {
    printf("%d", inode->block[i]);
  }
  printf("\n");
  //printf("\tindirect block: %d\n", inode->indirect_block);
}

void print_direntries_in_inode(int nodenum, int depth)
{
  int type = inodes[nodenum].type;

  //printf("node number: = %d\n", nodenum);
  if (inodes[nodenum].inuse == 1)
  {
    if (type == DIR)
    {
      for (int i = 0; i < NUMBLOCKS; i++)
      {
        if (inodes[nodenum].block[i] != 0)
        {
          for (int i = 0; i < depth; i++)
          {
            printf("  ");
          }

          //printf("inodes[nodenum].block[i] = %d\n", inodes[nodenum].block[i]);
          display_direntry_name(inodes[nodenum].block[i]);

          //printf("calling print_direntries_in_inode(%d)\n", inodes[nodenum].block[i]);
          //printf("\n");
          print_direntries_in_inode(inodes[nodenum].block[i], depth + 1);
        }
      }
    }
  }
  //printf("end of directories exist\n");
}

void list_inodes(int inuse)
{
  if (inuse < 0)
  {
    for (int i = 0; i < sb->numinodes; i++)
    {
      if (inodes[i].inuse == 1)
      {
        printf("inode: %d ", i);
        display_inodes_info(&inodes[i]);
      }
    }
  } else {
    for (int i = 0; i < sb->numinodes; i++)
    {
        printf("inode: %d ", i);
        display_inodes_info(&inodes[i]);
    }
  }
}

// direntry functions
int direntry_exists(char *fname, struct inode *inode)
{
  int entry_found = -1;
  //printf("looking for %s\n", fname);
  //display_inodes_info(inode);
  for (int i = 0; i < NUMBLOCKS; i++)
  {
    //printf("checking block %d", i);
    direntry *temp = &data[inode->block[i]];
    //display_direntry_info(inode->block[i], 0);
    //printf("%s\n", temp->name);
    if (strcmp(fname, temp->name) == 0)
    {
      //printf("match\n");
      entry_found = inode->block[i];
      break;
    }
  }
  //printf("returning from directory exists\n");
  return entry_found;
}

int create_new_direntry(char *fname, int data_block)
{
  int inode = set_inode();
  struct direntry *temp = data[data_block].data;
  temp->inodenum = inode;
  strcpy(temp->name, fname);
  return inode;
}

void display_direntry_name(int i)
{
  //printf("displaying direntry info depth = %d", depth);
  struct direntry *temp = &data[i];

  //printf("tabs printed");
  printf("%s", temp->name);
  if (inodes[temp->inodenum].type == DIR)
  {
    printf("/");
  }
  printf("\n");
}

void display_direntry_info(int i)
{
  //printf("displaying direntry info depth = %d", depth);
  struct direntry *temp = &data[i];

  //printf("tabs printed");
  printf("%d  %s", temp->inodenum, temp->name);
}

// data functions
void display_block_info(struct block *data)
{
  printf("block data:\n");
  printf("%s", data);
}
