CC = g++
CFLAGS = -Wall -std=c++17 -g -Wsign-compare
CFLAGS += -O3  
CRT=`pwd`
INCLUDE= -I/$(CRT)/.. -I$(CRT) 
LIB=-L..
DEPS=../libhtsim.a

all:	htsim_uec_df htsim_uec_sf

htsim_uec_df: main_uec_df.o firstfit.o ../libhtsim.a dragonfly_topology.o connection_matrix.o shortflows.o dragonfly_switch.o
	$(CC) $(CFLAGS) firstfit.o main_uec_df.o dragonfly_topology.o dragonfly_switch.o connection_matrix.o shortflows.o $(LIB) -lhtsim -o htsim_uec_df

htsim_uec_sf: main_uec_sf.o firstfit.o ../libhtsim.a slimfly_topology.o connection_matrix.o shortflows.o slimfly_switch.o
	$(CC) $(CFLAGS) firstfit.o main_uec_sf.o slimfly_topology.o slimfly_switch.o connection_matrix.o shortflows.o $(LIB) -lhtsim -o htsim_uec_sf

shortflows.o: shortflows.cpp ${DEPS}
	$(CC) $(INCLUDE) $(CFLAGS) -c shortflows.cpp 

connection_matrix.o: connection_matrix.cpp ${DEPS}
	$(CC) $(INCLUDE) $(CFLAGS) -c connection_matrix.cpp 

firstfit.o: firstfit.cpp ${DEPS}
	$(CC) $(INCLUDE) $(CFLAGS) -c firstfit.cpp

subflow_control.o: subflow_control.cpp subflow_control.h  ${DEPS}
	$(CC) $(INCLUDE) $(CFLAGS) -c subflow_control.cpp

fat_tree_topology.o: fat_tree_topology.cpp fat_tree_topology.h topology.h ${DEPS}
	$(CC) $(INCLUDE) $(CFLAGS) -c fat_tree_topology.cpp

dragonfly_topology.o: dragonfly_topology.cpp dragonfly_topology.h topology.h ${DEPS}
	$(CC) $(INCLUDE) $(CFLAGS) -c dragonfly_topology.cpp

slimfly_topology.o: slimfly_topology.cpp slimfly_topology.h topology.h ${DEPS}
	$(CC) $(INCLUDE) $(CFLAGS) -c slimfly_topology.cpp

fat_tree_switch.o: fat_tree_switch.h fat_tree_switch.cpp ${DEPS}
	$(CC) $(INCLUDE) $(CFLAGS) -c fat_tree_switch.cpp

dragonfly_switch.o: dragonfly_switch.h dragonfly_switch.cpp ${DEPS}
	$(CC) $(INCLUDE) $(CFLAGS) -c dragonfly_switch.cpp

slimfly_switch.o: slimfly_switch.h slimfly_switch.cpp ${DEPS}
	$(CC) $(INCLUDE) $(CFLAGS) -c slimfly_switch.cpp

main_uec_df.o: main_uec_df.cpp
	$(CC) $(INCLUDE) $(CFLAGS) -c main_uec_df.cpp

main_uec_sf.o: main_uec_sf.cpp
	$(CC) $(INCLUDE) $(CFLAGS) -c main_uec_sf.cpp

clean:	
	rm -f *.o htsim_ndp* htsim_swift* htsim_tcp* htsim_dctcp* htsim_roce* htsim_hpcc*
