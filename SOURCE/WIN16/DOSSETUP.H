zero(netstate,sizeof(netstate));set16(netstate+4,port);set16(netstate+6,timeout);set16(netstate+18,slen(host));copy(netstate+20,host,slen(host));set16(netstate+3912,nic);copy(netstate+3978,macoverride,slen(macoverride)+1);set16(netstate+4050,macmode);set16(netstate+4052,nictype);set16(netstate+4054,idport);copy(netstate+3996,ip,4);copy(netstate+4000,mask,4);copy(netstate+4004,gate,4);
 
