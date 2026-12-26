#pragma once
#include "modbus_tcp.h"
#include <algorithm>
#include <cctype>
#include <string>

namespace esphome::alphaess_gateway::acthor {
constexpr size_t MAX_BODY=8192, MAX_HEADER=4096;
struct HttpResult { modbus::TransportState state=modbus::TransportState::IO; unsigned status=0; std::string body; };
inline std::string trim(std::string value) {
  const auto first=value.find_first_not_of(" \t"),last=value.find_last_not_of(" \t");
  return first==std::string::npos ? "" : value.substr(first,last-first+1);
}
// HTTP/1.0 requests with Connection: close. Only a fixed read-only resource;
// redirects, encodings and ambiguous framing never become measurement data.
inline HttpResult read_http(const char *host,uint16_t port,uint64_t deadline) {
  HttpResult result;
  sockaddr_in target{}; target.sin_family=AF_INET; target.sin_port=htons(port);
  if (!host || !port || ::inet_pton(AF_INET,host,&target.sin_addr)!=1 || target.sin_addr.s_addr==INADDR_ANY) {
    result.state=modbus::TransportState::DISABLED; return result;
  }
  const int fd=::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
  modbus::Socket owner(fd);
  auto fail=[&](modbus::TransportState state) { result.state=state; result.body.clear(); return result; };
  if (fd<0 || fd>=FD_SETSIZE) return fail(modbus::TransportState::CONNECT);
  const int flags=::fcntl(fd,F_GETFL,0);
  if (flags<0 || ::fcntl(fd,F_SETFL,flags|O_NONBLOCK)<0) return fail(modbus::TransportState::IO);
#ifdef SO_NOSIGPIPE
  const int suppress=1; ::setsockopt(fd,SOL_SOCKET,SO_NOSIGPIPE,&suppress,sizeof(suppress));
#endif
  if (::connect(fd,reinterpret_cast<sockaddr *>(&target),sizeof(target))<0) {
    if (errno!=EINPROGRESS && errno!=EWOULDBLOCK) return fail(modbus::TransportState::CONNECT);
    if (!modbus::ready(fd,true,deadline)) return fail(modbus::TransportState::TIMEOUT);
    int error=0; socklen_t size=sizeof(error);
    if (::getsockopt(fd,SOL_SOCKET,SO_ERROR,&error,&size)<0 || error) return fail(modbus::TransportState::CONNECT);
  }
  const std::string request=std::string("GET /data.jsn HTTP/1.0\r\nHost: ")+host+":"+std::to_string(port)+
      "\r\nAccept: application/json\r\nConnection: close\r\n\r\n";
  size_t sent=0;
  while (sent<request.size()) {
    if (!modbus::ready(fd,true,deadline)) return fail(modbus::TransportState::TIMEOUT);
    int send_flags=0;
#ifdef MSG_NOSIGNAL
    send_flags=MSG_NOSIGNAL;
#endif
    const auto n=::send(fd,request.data()+sent,request.size()-sent,send_flags);
    if (n>0) sent+=size_t(n);
    else if (n<0 && (errno==EAGAIN || errno==EWOULDBLOCK || errno==EINTR)) continue;
    else return fail(modbus::TransportState::IO);
  }
  std::string incoming; incoming.reserve(4096);
  size_t body_start=std::string::npos, content_length=0;
  bool have_length=false;
  auto complete=[&]() { result.body=incoming.substr(body_start); result.state=modbus::TransportState::OK; return result; };
  for (;;) {
    if (!modbus::ready(fd,false,deadline)) return fail(modbus::TransportState::TIMEOUT);
    char bytes[512]; const auto n=::recv(fd,bytes,sizeof(bytes),0);
    if (n<0 && (errno==EAGAIN || errno==EWOULDBLOCK || errno==EINTR)) continue;
    if (n==0) {
      if (body_start!=std::string::npos && !have_length && incoming.size()>body_start) return complete();
      return fail(modbus::TransportState::FRAME);
    }
    if (n<0) return fail(modbus::TransportState::IO);
    if (incoming.size()+size_t(n)>MAX_HEADER+MAX_BODY) return fail(modbus::TransportState::FRAME);
    incoming.append(bytes,size_t(n));
    if (body_start==std::string::npos) {
      const auto end=incoming.find("\r\n\r\n");
      if (end==std::string::npos) { if (incoming.size()>MAX_HEADER) return fail(modbus::TransportState::FRAME); continue; }
      body_start=end+4;
      if (body_start>MAX_HEADER) return fail(modbus::TransportState::FRAME);
      const auto line_end=incoming.find("\r\n");
      const auto line=incoming.substr(0,line_end);
      if (line.size()<12 || (line.substr(0,9)!="HTTP/1.0 " && line.substr(0,9)!="HTTP/1.1 ") ||
          !std::isdigit(static_cast<unsigned char>(line[9])) || !std::isdigit(static_cast<unsigned char>(line[10])) ||
          !std::isdigit(static_cast<unsigned char>(line[11])) || (line.size()>12 && line[12]!=' ')) return fail(modbus::TransportState::FRAME);
      result.status=unsigned(line[9]-'0')*100+unsigned(line[10]-'0')*10+unsigned(line[11]-'0');
      if (result.status!=200) return fail(modbus::TransportState::FRAME);
      for (size_t pos=line_end+2;pos<end;) {
        const auto next=incoming.find("\r\n",pos);
        if (next==std::string::npos || next>end) return fail(modbus::TransportState::FRAME);
        const auto header=incoming.substr(pos,next-pos); const auto colon=header.find(':');
        if (colon==std::string::npos || !colon || header.front()==' ' || header.front()=='\t') return fail(modbus::TransportState::FRAME);
        std::string name=header.substr(0,colon);
        std::transform(name.begin(),name.end(),name.begin(),[](unsigned char c) { return char(std::tolower(c)); });
        const auto value=trim(header.substr(colon+1));
        if (name=="transfer-encoding" || (name=="content-encoding" && value!="identity")) return fail(modbus::TransportState::FRAME);
        if (name=="content-length") {
          if (have_length || value.empty()) return fail(modbus::TransportState::FRAME);
          have_length=true;
          for (unsigned char c:value) {
            if (c<'0' || c>'9') return fail(modbus::TransportState::FRAME);
            content_length=content_length*10+unsigned(c-'0');
            if (content_length>MAX_BODY) return fail(modbus::TransportState::FRAME);
          }
          if (!content_length) return fail(modbus::TransportState::FRAME);
        }
        pos=next+2;
      }
    }
    const auto length=incoming.size()-body_start;
    if (length>MAX_BODY || (have_length && length>content_length)) return fail(modbus::TransportState::FRAME);
    if (have_length && length==content_length) return complete();
  }
}
}  // namespace esphome::alphaess_gateway::acthor
