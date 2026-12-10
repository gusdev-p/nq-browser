include config.mk

ifeq ($(VERBOSE),1)
	verbose += --verbose
endif

all:
	$(MAKE) compile-all

cleandist:
	rm -rf $(DIST)
	@echo "'$(DIST)'' cleaned!"

compile:
	cmake --build $(DIST)
	@echo "Project compiled!"

compile-all:
	cmake -B $(DIST) -G Ninja
	$(MAKE) compile
	@echo "Project all compiled!"

compile-full:
	$(MAKE) cleandist
	$(MAKE) compile-all
	@echo "Project full compiled! (cleandist + compile-all)"
ifeq ($(AUTORUN),1) # first time in my entire life that I use the 'if' statement in a Makefile :0
		@echo "Auto running NQ-Browser..."
		./$(DIST)/nq-browser $(verbose)
else
		@echo "To execute or test the browser use: 'make test' ;)"
endif

test:
	./$(DIST)/nq-browser $(verbose)

help:
	@echo "NQ-Browser Makefile help:"
	@echo "-------------------------"
	@echo "cleandist: Cleans the 'DIST' variable location. Default value 'BUILD'"
	@echo "compile: Compiles the project, don't regenerate modified files and don't clean the 'DIST' directory."
	@echo "compile-all: Compiles the project regenerating modified files, but don't clean the 'DIST' directory."
	@echo "compile-full: Complies the project regenerating modified files and cleaning old compilations."
	@echo "test: Executes the NQ-Browser."
	@echo "help: Display this message"