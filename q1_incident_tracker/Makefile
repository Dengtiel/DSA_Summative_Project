CC      = gcc
CFLAGS  = -Wall -Wextra -g
LDFLAGS = -lpthread

all: incident_tracker

incident_tracker: incident_tracker.c
	$(CC) $(CFLAGS) -o incident_tracker incident_tracker.c $(LDFLAGS)

clean:
	rm -f incident_tracker.exe session.log
