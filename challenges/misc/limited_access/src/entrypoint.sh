#!/bin/sh
# Start the utmp presence daemon so `finger @host` lists mblanchard as logged
# in, then hand over to inetd as PID 1.
/usr/sbin/utmp_presence mblanchard localhost &
exec /usr/sbin/inetd -d
