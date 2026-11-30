/* Included once after recvfile(), before sendfile(). No protocol change.
 * Retain wire ownership while waiting for the receiver's RESULT. */
static int ll_confirm_result(const char *remote,u32 bytes,u32 crc){
 u32 saved=timeoutms,start,elapsed;int st;
 timeoutms=ll_ack_budget(saved,llflow_enabled?LLFLOW_WINDOW:bytes,llflow_enabled||ll_peer_win16);
 ll_ack_waiting=1;
 logline("AUAT TX awaiting receiver RESULT (not yet CRC confirmed)");
 logline(remote);lognum("File bytes",bytes);lognum("Expected CRC32 (decimal)",crc);
 lognum("RESULT timeout ms",timeoutms);
#ifdef GUI
 gui_status("File sent to socket | Awaiting receiver CRC confirmation");
#endif
 start=GetTickCount();st=statusin(RESULT);elapsed=GetTickCount()-start;
 timeoutms=saved;ll_ack_waiting=0;
 lognum("RESULT wait elapsed ms",elapsed);
 if(st==OK){logline("AUAT TX PASS: receiver confirmed CRC and file commit");
#ifdef GUI
 gui_status("Transfer complete | Receiver CRC confirmed");
#endif
 }else if(st<0){transport_failed=1;logline("AUAT TX UNCONFIRMED: RESULT missing; verify destination before retry");
#ifdef GUI
 gui_status("Transfer unconfirmed | Verify destination before retry");
#endif
 }else{lognum("AUAT TX receiver rejected, status",(u32)st);
#ifdef GUI
 gui_status("Transfer rejected by receiver | See LLHOST.LOG");
#endif
 }
 return st;
}
