#if !defined(__INC_IP_BAN_H__)
#define __INC_IP_BAN_H__

extern bool LoadBanIP(const char* filename);
extern bool IsBanIP(struct in_addr in);

#endif // __INC_IP_BAN_H__
