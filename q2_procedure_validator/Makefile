CC     = gcc
CFLAGS = -Wall -Wextra -g

all: procedure_validator

procedure_validator: procedure_validator.c
	$(CC) $(CFLAGS) -o procedure_validator procedure_validator.c

clean:
	rm -f procedure_validator.exe audit.log
