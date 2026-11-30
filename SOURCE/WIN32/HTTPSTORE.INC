/* Activity hooks are optional for standalone storage fixtures. */
#ifndef HTTP_ACTIVITY
#define HTTP_ACTIVITY 0
#endif
/* Uploads are opt-in, separate from download root, and committed without replace. */
static void pu_fail(const char*status){if(hf!=INVALID_HANDLE_VALUE){CloseHandle(hf);hf=INVALID_HANDLE_VALUE;}if(pu_staged){DeleteFileA(pu_tmp);pu_staged=0;}hleft=0;logline(status);http_header(status,0);}
static void pu_written(void){BY_HANDLE_FILE_INFORMATION info;
 if((pu_crc^0xffffffffUL)!=pu_want){pu_fail("422 CRC Mismatch");return;}
 if(!FlushFileBuffers(hf)){pu_fail("500 Write Failure");return;}
 if(!CloseHandle(hf)){hf=INVALID_HANDLE_VALUE;pu_fail("500 Close Failure");return;}hf=INVALID_HANDLE_VALUE;
 hf=CreateFileA(pu_tmp,GENERIC_READ,0,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
 if(hf==INVALID_HANDLE_VALUE||!GetFileInformationByHandle(hf,&info)||info.nFileSizeHigh||info.nFileSizeLow!=pu_size){pu_fail("500 Readback Failure");return;}
 pu_left=pu_size;pu_crc=0xffffffffUL;hstate=4;
#if HTTP_ACTIVITY
 hv_progress(pu_size,"Verifying disk / CRC",1);
#endif
}
static void pu_body(const char*p,unsigned n){DWORD z;if(n>pu_left){pu_fail("400 Excess Body");return;}if(n&&(!WriteFile(hf,p,n,&z,0)||z!=n)){pu_fail("500 Write Failure");return;}pu_crc=crcstep(pu_crc,(const u8*)p,n);pu_left-=n;
#if HTTP_ACTIVITY
 hv_progress(pu_size-pu_left,"Receiving",0);
#endif
 if(!pu_left)pu_written();}
static void pu_begin(unsigned end){DWORD a;unsigned long size,crc;char dir[260];
 if(!pu_enabled){pu_fail("403 Upload Disabled");return;}
 if(!pu_request(hrequest,end,hname,&size,&crc)){pu_fail("400 Invalid PUT");return;}
#if HTTP_ACTIVITY
 hv_begin(2,hname,(DWORD)size);
#endif
 if(slen(hroot)+9+13+2>=sizeof(dir)){pu_fail("500 Root Too Long");return;}
 textcopy(dir,hroot);textcopy(dir+slen(dir),"\\UPLOADS");a=GetFileAttributesA(dir);if(a==0xffffffffUL){if(!CreateDirectoryA(dir,0)){pu_fail("500 Upload Directory");return;}a=GetFileAttributesA(dir);}
 if(a==0xffffffffUL||!(a&FILE_ATTRIBUTE_DIRECTORY)||(a&0x400UL)){pu_fail("403 Upload Directory");return;}
 textcopy(pu_dst,dir);textcopy(pu_dst+slen(pu_dst),"\\");textcopy(pu_dst+slen(pu_dst),hname);
 textcopy(pu_tmp,dir);textcopy(pu_tmp+slen(pu_tmp),"\\LLPUT.$$$");
 if(GetFileAttributesA(pu_dst)!=0xffffffffUL){pu_fail("409 Destination Exists");return;}
 if(hn-end>size){pu_fail("400 Excess Body");return;}
 hf=CreateFileA(pu_tmp,GENERIC_WRITE,0,0,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,0);if(hf==INVALID_HANDLE_VALUE){pu_fail("409 Staging Unavailable");return;}
 pu_staged=1;pu_size=pu_left=size;pu_want=crc;pu_crc=0xffffffffUL;hstate=3;logline("HTTP PUT");logline(hname);pu_body(hrequest+end,hn-end);}
static void pu_readback(void){DWORD z,want;char hex[9];unsigned i;u32 c;
 if(pu_left){want=pu_left>sizeof(hbuf)?sizeof(hbuf):pu_left;if(!ReadFile(hf,hbuf,want,&z,0)||!z){pu_fail("500 Readback Failure");return;}pu_crc=crcstep(pu_crc,(u8*)hbuf,z);pu_left-=z;hlast=GetTickCount();return;}
 if((pu_crc^0xffffffffUL)!=pu_want||!ReadFile(hf,hbuf,1,&z,0)||z){pu_fail("500 Readback CRC");return;}
 if(!CloseHandle(hf)){hf=INVALID_HANDLE_VALUE;pu_fail("500 Close Failure");return;}hf=INVALID_HANDLE_VALUE;
 if(!MoveFileA(pu_tmp,pu_dst)){pu_fail("409 Commit Failed");return;}pu_staged=0;
 c=pu_want;for(i=0;i<8;i++){hex[7-i]="0123456789ABCDEF"[c&15];c>>=4;}hex[8]=0;
 textcopy(hbuf,"HTTP/1.0 201 Created\r\nContent-Length: 0\r\nX-CRC32: ");textcopy(hbuf+slen(hbuf),hex);textcopy(hbuf+slen(hbuf),"\r\nConnection: close\r\n\r\n");hout=slen(hbuf);hpos=0;hleft=0;hstate=2;
 
#if HTTP_ACTIVITY
 hv_committed();
#endif
 lognum("HTTP PUT committed bytes",pu_size);logline(pu_dst);logline(hex);}
