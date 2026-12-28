/* Real guest file-backed source paging and rename/short-path regression.
 * Leave files in the owned installation for independent host verification. */
static BOOL io_regression(char *path, char *leaf, DWORD *result)
{
 enum { source_size = 65573, copy_size = source_size - 7 };
 static BYTE block[4096];
 HANDLE source=INVALID_HANDLE_VALUE, target=INVALID_HANDLE_VALUE, mapping=0;
 BYTE *view=0; DWORD i, offset, count, got, attributes, error=0, stage=1;
 char original[MAX_PATH], temporary[MAX_PATH], destination[MAX_PATH];
 BOOL passed=FALSE;
 lstrcpyA(leaf,"LFRSRC.BIN");
 source=CreateFileA(path,GENERIC_READ|GENERIC_WRITE,0,0,CREATE_NEW,0,0);
 if(source==INVALID_HANDLE_VALUE)goto done;
 for(offset=0;offset<source_size;offset+=count) {
  count=source_size-offset;if(count>sizeof(block))count=sizeof(block);
  for(i=0;i<count;i++)block[i]=(BYTE)((offset+i)*31+7);
  if(!WriteFile(source,block,count,&got,0)||got!=count)goto done;
 }
 stage=2;
 if(!FlushFileBuffers(source))goto done;
 mapping=CreateFileMappingA(source,0,PAGE_READONLY,0,0,0);
 if(!mapping)goto done;
 view=MapViewOfFile(mapping,FILE_MAP_READ,0,0,0);
 if(!view)goto done;
 lstrcpyA(leaf,"LFRCOPY.BIN");
 target=CreateFileA(path,GENERIC_READ|GENERIC_WRITE,0,0,CREATE_NEW,0,0);
 if(target==INVALID_HANDLE_VALUE)goto done;
 /* Do not touch the mapped source before WriteFile. Both ends are unaligned,
  * and the range exceeds the original converter's 4K and 16K buffers. */
 stage=3;
 if(!WriteFile(target,view+3,copy_size,&got,0)||got!=copy_size)goto done;
 result[2]=got;
 stage=4;
 if(SetFilePointer(target,0,0,FILE_BEGIN)!=0)goto done;
 for(offset=0;offset<copy_size;offset+=count) {
  count=copy_size-offset;if(count>sizeof(block))count=sizeof(block);
  if(!ReadFile(target,block,count,&got,0)||got!=count)goto done;
  for(i=0;i<count;i++)if(block[i]!=(BYTE)((offset+i+3)*31+7)) {
   SetLastError(ERROR_INVALID_DATA);goto done;
  }
 }
 stage=5;
 lstrcpyA(leaf,"SAMPLE~1");lstrcpyA(original,path);
 lstrcpyA(leaf,"!$LFR$.TMP");lstrcpyA(temporary,path);
 lstrcpyA(leaf,"Sample directory");lstrcpyA(destination,path);
 if(!CreateDirectoryA(original,0))goto done;
 lstrcpyA(leaf,"SAMPLE~1\\witness.bin");
 {
  HANDLE child=CreateFileA(path,GENERIC_WRITE,0,0,CREATE_NEW,0,0);
  BOOL wrote;
  if(child==INVALID_HANDLE_VALUE)goto done;
  wrote=WriteFile(child,"LFN-data",8,&got,0)&&got==8;
  if(!CloseHandle(child)||!wrote)goto done;
 }
 stage=6;
 if(!MoveFileA(original,temporary)||!MoveFileA(temporary,destination))goto done;
 stage=7;
 for(i=0;i<2;i++) {
  HANDLE child;
  if(i)lstrcpyA(leaf,"Sample directory\\witness.bin");
  child=CreateFileA(path,GENERIC_READ,0,0,OPEN_EXISTING,0,0);
  BOOL matched;
  if(child==INVALID_HANDLE_VALUE)goto done;
  matched=ReadFile(child,block,8,&got,0)&&got==8;
  if(matched)for(i=0;i<8;i++)if(block[i]!=(BYTE)"LFN-data"[i])matched=FALSE;
  if(!CloseHandle(child)||!matched)goto done;
 }
 stage=8;
 lstrcpyA(leaf,"LFN delete witness.tmp");
 {
  HANDLE child=CreateFileA(path,GENERIC_WRITE,0,0,CREATE_NEW,0,0);
  if(child==INVALID_HANDLE_VALUE)goto done;
  if(!CloseHandle(child))goto done;
 }
 if(!SetFileAttributesA(path,FILE_ATTRIBUTE_READONLY))goto done;
 if(DeleteFileA(path)||GetLastError()!=ERROR_ACCESS_DENIED) {
  SetLastError(ERROR_INVALID_DATA);goto done;
 }
 if(!SetFileAttributesA(path,FILE_ATTRIBUTE_NORMAL)||!DeleteFileA(path))goto done;
 if(GetFileAttributesA(path)!=INVALID_FILE_ATTRIBUTES||GetLastError()!=ERROR_FILE_NOT_FOUND) {
  SetLastError(ERROR_INVALID_DATA);goto done;
 }
 stage=9;
 if(DeleteFileA(path)){SetLastError(ERROR_INVALID_DATA);goto done;}
 if(GetLastError()!=ERROR_FILE_NOT_FOUND)goto done;
 stage=10;
 /* Local Win95 VFAT enumerates files only. The mapped provider separately
  * rejects an opened directory with ACCESS_DENIED in vdd-contract.c. */
 attributes=GetFileAttributesA(destination);
 if(attributes==INVALID_FILE_ATTRIBUTES || !(attributes&FILE_ATTRIBUTE_DIRECTORY))goto done;
 SetLastError(ERROR_SUCCESS);
 if(DeleteFileA(destination)){SetLastError(ERROR_INVALID_DATA);goto done;}
 if(GetLastError()!=ERROR_FILE_NOT_FOUND)goto done;
 if(GetFileAttributesA(destination)!=attributes){SetLastError(ERROR_INVALID_DATA);goto done;}
 result[3]=1;passed=TRUE;
done:
 error=passed?0:GetLastError();
 if(view&&!UnmapViewOfFile(view))passed=FALSE;
 if(mapping&&!CloseHandle(mapping))passed=FALSE;
 if(target!=INVALID_HANDLE_VALUE&&!CloseHandle(target))passed=FALSE;
 if(source!=INVALID_HANDLE_VALUE&&!CloseHandle(source))passed=FALSE;
 result[0]=passed?0:stage;result[1]=error;
 return passed;
}
