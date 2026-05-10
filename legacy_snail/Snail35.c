//2011.04.24 improve add_to_pos/neg_in & add_to_pos/neg_watched_in process
//2011.05.03 improve assing_var_value process
//2011.05.04 add manage_clauses
//2011.07.08 add memory management
//2001.07.15 add manage_clauses again
//2011.07.19 add choose_node_dom_deg_last_time
//2011.07.22 improve DELETE_RATE and MANAGE_TIME
#include "Snail35.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *TRACE_FILE_NAME=NULL;
FILE *TRACE_FP=NULL;
int TRACE_STEP=0;
int TRACE_LIMIT=0;
int TRACE_LEVEL=0;
int TRACE_CHOSEN_NODE=0;
int TRACE_CHOSEN_VALUE=0;
int TRACE_ACTIVE_NODES_BEFORE=0;
int TRACE_ACTIVE_ACTIONS_BEFORE=0;
int TRACE_DSATUR_CANDIDATE_NODES=0;
int TRACE_DSATUR_ACTIONS=0;
int TRACE_DSATUR_PLUS_TIES=0;
int TRACE_DSATUR_PLUS_RANK=0;
int TRACE_NB_UNIT_BEFORE=0;
int TRACE_NB_BACK_BEFORE=0;
int TRACE_NB_CLAUSES_BEFORE=0;
int TRACE_ACTIONS_AFTER_ASSIGN=-1;
int TRACE_ACTIONS_AFTER_PROP=-1;
int TRACE_BACK_AFTER=-1;
int TRACE_CLAUSES_AFTER=-1;

int count_active_actions(void);
int count_candidate_actions(void);
int count_last_time_candidate_rank(void);
int count_dsatur_plus_ties(void);
void trace_branch_state(int chosen_node,int chosen_value);
void trace_finish_decision(void);

#define LINUX       FALSE
#define CHECK_ERROR FALSE

#if LINUX
//for linux
#include <limits.h>
#include <sys/times.h>
#include <sys/types.h>
#define CLK_TCK  100
//linux
#else
//for windows 
#include <time.h>
//windows
#endif

//for test
void my_parse_parameters(int argc,char *argv[]) {
	NB_VALUE=7;
	INPUT_FILE="C:\\Documents and Settings\\XPMUser\\ùùùù\\Data\\p30e217s4";
}
//test

int assign_value(int node,int value) {	
	int *neibors,neibor,var,neibor_var;
	var=from_node_value_to_var(node,value);
	push(node,NODE_STACK);
	node_value[node]=value;
	node_state[node]=PASSIVE;
	if(var_state[var]==ACTIVE) {
		if(branching_node[node]==TRUE) {
			if(assign_var_value_true(var,DECISION)==NONE)
				return NONE;
		}else if(node_nb_value[node]==1) {
			if(assign_var_value_true(var,UP)==NONE)
				return NONE;
		}else 
			printf("error_assign_value1...\n");
	}
	if(symmetry[value]==TRUE) {	
		push(value,broken_symmetry_stack);
		symmetry[value]=FALSE;
	}
	neibors=node_neibors[node];
	for(neibor=*neibors;neibor!=NONE;neibor=*(++neibors)) {
		if((node_state[neibor]==ACTIVE) && (node_value_state[neibor][value]==ACTIVE)) {	
			neibor_var=from_node_value_to_var(neibor,value);
			if(var_state[neibor_var]==ACTIVE) {
				if(assign_var_value_false(neibor_var,var)==NONE)
					return NONE;
			}
			node_value_state[neibor][value]=PASSIVE;
			push(neibor,NODE_CHANGE_STACK);		
			push(value,NODE_CHANGE_STACK);
			node_nb_value[neibor]--;			
			if(node_nb_value[neibor]==0) {
				clause_learning(neibor,var);
				return NONE;			
			}
			else if(node_nb_value[neibor]==1) 
				push(neibor,UNITNODE_STACK);
		}
	}
	return TRUE;
}

int reset_color_context(int backtracking_node) {
	int i,node,temp_node,temp_value;
	do {	
		do {
			node=pop(NODE_STACK);
			node_state[node]=ACTIVE;
		}while(node!=backtracking_node);
		for(i=saved_node_change_stack[node];i<NODE_CHANGE_STACK_fill_pointer;i=i+2) {
			temp_node=NODE_CHANGE_STACK[i];
			node_value_state[temp_node][NODE_CHANGE_STACK[i+1]]=ACTIVE;
			node_nb_value[temp_node]++;
		}
		NODE_CHANGE_STACK_fill_pointer=saved_node_change_stack[node];
		for(i=saved_broken_symmetry_stack[node];i<broken_symmetry_stack_fill_pointer;i++) {
			temp_value=broken_symmetry_stack[i];
			symmetry[temp_value]=TRUE;
		}
		broken_symmetry_stack_fill_pointer=saved_broken_symmetry_stack[node];
		return TRUE;
	}while(NODE_STACK_fill_pointer>0);
	return FALSE;
}

int reset_sat_context(int backtracking_var,int backtracking_node) {
	int i,var;
	do {
		do {
			var=pop(VAR_STACK);
			var_state[var]=ACTIVE;
		}while(var!=backtracking_var);
		for(i=saved_var_change_stack[backtracking_node];i<VAR_CHANGE_STACK_fill_pointer;i++) {
			var=VAR_CHANGE_STACK[i];
			var_state[var]=ACTIVE;
			if(var_reason[var]<SYMMETRY)
				clause_delete_state[-var_reason[var]]=TRUE;
		}
		VAR_CHANGE_STACK_fill_pointer=saved_var_change_stack[backtracking_node];		
		for(i=saved_clause_state_change_stack[backtracking_node];i<CLAUSE_STATE_CHANGE_STACK_fill_pointer;i++) {
			clause_state[CLAUSE_STATE_CHANGE_STACK[i]]=ACTIVE;
		}
		CLAUSE_STATE_CHANGE_STACK_fill_pointer=saved_clause_state_change_stack[backtracking_node];
		push(NB_CLAUSES,UNITCLAUSE_STACK);
		return TRUE;
	}while(VAR_STACK_fill_pointer>0);
	return FALSE;
}

int intelligent_backtracking(void) { 
	int backtracking_var,backtracking_node,backtracking_value;
again:
	NB_BACK++;
	UNITNODE_STACK_fill_pointer=0;
	UNITCLAUSE_STACK_fill_pointer=0;
	if(!BACK_LEVEL)
		return FALSE;
	backtracking_var=VAR_STACK[BACK_LEVEL];
	from_var_to_node_value(backtracking_var,&backtracking_node,&backtracking_value);
	if(reset_color_context(backtracking_node)==FALSE)
		printf("error_intelligent_backtracking1...\n");		
	if(reset_sat_context(backtracking_var,backtracking_node)==FALSE)
		printf("error_intelligent_backtracking2...\n");
	LEVEL=BACK_LEVEL;
	TIME=var_assign_time[backtracking_var];
	if(symmetry[backtracking_value]==TRUE)
		if(remove_symmetry(backtracking_node,backtracking_value)==NONE)
			goto again;
	return TRUE;
}

int unitnode_propagation(void) {	
	int unitnode_position,unitnode,value;
	for(unitnode_position=0;unitnode_position<UNITNODE_STACK_fill_pointer;unitnode_position++) {
		unitnode=UNITNODE_STACK[unitnode_position];
		if(node_state[unitnode]==ACTIVE) {
			NB_UNIT++;
			value=get_active_value(unitnode);
#if CHECK_ERROR
			if(value==NONE) 
				printf("error_unitnode_propagation...\n");
#endif
			branching_node[unitnode]=FALSE;
			if(assign_value(unitnode,value)==NONE)	
				return NONE;			
		}
	}	
	UNITNODE_STACK_fill_pointer=0;
	return TRUE;
}

int unitpropagation(void) {
	do {
		if(unitnode_propagation()==NONE)
			return NONE;
		if(unitclause_propagation()==NONE)
			return NONE;
	}while((UNITNODE_STACK_fill_pointer>0) || (UNITCLAUSE_STACK_fill_pointer>0));
	return TRUE;
}

#if CHECK_ERROR
void check_consistency_unitclause(int *unitclause) {	//ensure that there is only one ACTIVE variable in unitclause
	int i,var,flg;
	for(i=0,flg=0;unitclause[i]!=NONE;i=i+2) {
		var=unitclause[i];
		if(var_state[var]==ACTIVE)
			flg++;
	}
	if(flg!=1)
		printf("error_check_consistency_unitclause...\n");
}
#endif

int find_unitvar_and_varform(int *unitclause,int *unitvar,int *varform) {
	int i;
	for(i=0;i<=2;i=i+2) {
		*unitvar=unitclause[i];
		*varform=unitclause[i+1];
		if(var_state[*unitvar]==ACTIVE) {
#if CHECK_ERROR
			check_consistency_unitclause(unitclause);
#endif
			return TRUE;
		}
	}
	return NONE;
}

int unitvar_assign_value(int unitvar,int var_value,int reason_clause) {
	int i,node,value;
	from_var_to_node_value(unitvar,&node,&value);
	clause_delete_state[-reason_clause]=FALSE;
	if(var_value==TRUE) {
		if(node_state[node]==ACTIVE) {
			if(node_value_state[node][value]==ACTIVE) {
				NB_CLAUSE_USED++;
				if(assign_var_value_true(unitvar,reason_clause)==NONE)
					return NONE;
				for(i=0;i<NB_VALUE;i++) {
					if((i!=value) && (node_value_state[node][i]==ACTIVE)) {
						node_value_state[node][i]=PASSIVE;
						push(node,NODE_CHANGE_STACK);		
						push(i,NODE_CHANGE_STACK);
						node_nb_value[node]--;
					}
				}
				push(node,UNITNODE_STACK);
			}else {
				return NONE;
			}		
		}else {
			if(node_value[node]==value) {
				printf("error_unitvar_assign_value_true...\n");
			}
			else {
				return NONE;
			}
		}
	}else {
		if(node_state[node]==ACTIVE) {
			if(node_value_state[node][value]==ACTIVE) {
				NB_CLAUSE_USED++;
				if(assign_var_value_false(unitvar,reason_clause)==NONE) {
					return NONE;
				}				
				node_value_state[node][value]=PASSIVE;
				push(node,NODE_CHANGE_STACK);
				push(value,NODE_CHANGE_STACK);
				node_nb_value[node]--;
				if(node_nb_value[node]==1) {
					push(node,UNITNODE_STACK);
				}
				if(node_nb_value[node]==0) {
					clause_learning(node,reason_clause);
					return NONE;
				}
			}else {
				printf("error_unitvar_assign_value_false1...\n");
			}
		}else {
			if(node_value[node]==value) {
				return NONE;
			}else {
				var_state[unitvar]=ACTIVE;
				printf("error_unitvar_assign_value_false2...\n");
			}
		}
	}
	return TRUE;
}

int unitclause_propagation(void) {
	int unitclause_position,unitvar,varform,clause;
	for(unitclause_position=0;unitclause_position<UNITCLAUSE_STACK_fill_pointer;unitclause_position++) {
		clause=UNITCLAUSE_STACK[unitclause_position];
		if(find_unitvar_and_varform(clauses[clause],&unitvar,&varform)==TRUE) {
			if(unitvar_assign_value(unitvar,varform,-UNITCLAUSE_STACK[unitclause_position])==NONE)
				return NONE;
		}
	}
	UNITCLAUSE_STACK_fill_pointer=0;
	return TRUE;
}

int assign_var_value_true(int var,int reason) {
	int memory_clauses_pointer,pre_memory_clauses_pointer,clause;
	int i,node,value,brother_var,new_var,temp_var;
	var_reason[var]=reason;
	var_state[var]=PASSIVE;
	var_value[var]=TRUE;
	var_assign_time[var]=TIME++;
	var_assign_level[var]=LEVEL;
	push(var,VAR_CHANGE_STACK);
	for(memory_clauses_pointer=pos_in[var];(memory_clauses_pointer!=NONE) && (memory_clauses[memory_clauses_pointer].clause!=NONE);
	memory_clauses_pointer=memory_clauses[memory_clauses_pointer].next) {
		clause=memory_clauses[memory_clauses_pointer].clause;
		if(clause_state[clause]==ACTIVE) {
			clause_state[clause]=PASSIVE;
			push(clause,CLAUSE_STATE_CHANGE_STACK);
		}
	}	
	pre_memory_clauses_pointer=neg_watched_in[var];
	for(memory_clauses_pointer=neg_watched_in[var];(memory_clauses_pointer!=NONE) && (memory_clauses[memory_clauses_pointer].clause!=NONE);
	memory_clauses_pointer=memory_clauses[memory_clauses_pointer].next) {
		clause=memory_clauses[memory_clauses_pointer].clause;
		if(clause_state[clause]==ACTIVE) {
			new_var=clauses[clause][2];
#if CHECK_ERROR
			if(new_var==NONE) 
				printf("error_assign_var_value_true1...\n");
#endif
			if(var!=clauses[clause][0]) {
				if(var==clauses[clause][2]) {
					swap(&clauses[clause][0],&clauses[clause][2]);
					swap(&clauses[clause][1],&clauses[clause][3]);
				}	
				else {
					printf("error_assign_var_value_true2...\n");
				}					
			}
			new_var=clauses[clause][4];
			if(new_var==NONE) 
				push(clause,UNITCLAUSE_STACK);
			for(i=4;clauses[clause][i]!=NONE;i=i+2) {
				new_var=clauses[clause][i];
				if(var_state[new_var]==ACTIVE) {
					swap(&clauses[clause][0],&clauses[clause][i]);
					swap(&clauses[clause][1],&clauses[clause][i+1]);
					if(clauses[clause][1]==TRUE) 
						add_to_pos_watched_in(new_var,clause);
					else 
						add_to_neg_watched_in(new_var,clause);
					memory_clauses[memory_clauses_pointer].clause=TRUE;
					SIZE--;
					if(neg_watched_in[var]==memory_clauses_pointer) {
						pre_memory_clauses_pointer=neg_watched_in[var];
						neg_watched_in[var]=memory_clauses[memory_clauses_pointer].next;
					}else {
						memory_clauses[pre_memory_clauses_pointer].next=memory_clauses[memory_clauses_pointer].next;
						memory_clauses_pointer=pre_memory_clauses_pointer;
					} 
					break;
				}
			}
			if(clauses[clause][i]==NONE) {
				temp_var=clauses[clause][2];
				if(var_state[temp_var]==PASSIVE) {
#if CHECK_ERROR
					if(clauses[clause][3]==var_value[temp_var])
						printf("error_assign_var_value_false3...\n");
#endif
					clause_learning(-clause,var);
					return NONE;
				}else
					push(clause,UNITCLAUSE_STACK);
			}
		}
		pre_memory_clauses_pointer=memory_clauses_pointer;
	}
	from_var_to_node_value(var,&node,&value);
	for(i=0;i<NB_VALUE;i++) {
		if(i!=value) {
			brother_var=from_node_value_to_var(node,i);
			if(var_state[brother_var]==ACTIVE) {
				if(assign_var_value_false(brother_var,var)==NONE)
					return NONE;
			}
		}
	}
	return TRUE;
}

int assign_var_value_false(int var,int reason) {
	int memory_clauses_pointer,pre_memory_clauses_pointer,clause;
	int i,new_var,temp_var;
	var_reason[var]=reason;
	var_state[var]=PASSIVE;
	var_value[var]=FALSE;
	var_assign_time[var]=TIME++;
	var_assign_level[var]=LEVEL;
	push(var,VAR_CHANGE_STACK);
	for(memory_clauses_pointer=neg_in[var];(memory_clauses_pointer!=NONE) && (memory_clauses[memory_clauses_pointer].clause!=NONE);
	memory_clauses_pointer=memory_clauses[memory_clauses_pointer].next) {
		clause=memory_clauses[memory_clauses_pointer].clause;
		if(clause_state[clause]==ACTIVE) {
			clause_state[clause]=PASSIVE;
			push(clause,CLAUSE_STATE_CHANGE_STACK);
		}
	}
	pre_memory_clauses_pointer=pos_watched_in[var];
	for(memory_clauses_pointer=pos_watched_in[var];(memory_clauses_pointer!=NONE) && (memory_clauses[memory_clauses_pointer].clause!=NONE);
	memory_clauses_pointer=memory_clauses[memory_clauses_pointer].next) {
		clause=memory_clauses[memory_clauses_pointer].clause;
		if(clause_state[clause]==ACTIVE) {
			new_var=clauses[clause][2];
#if CHECK_ERROR
			if(new_var==NONE) 
				printf("error_assign_var_value_false1...\n");
#endif
			if(var!=clauses[clause][0]) {
				if(var==clauses[clause][2]) {
					swap(&clauses[clause][0],&clauses[clause][2]);
					swap(&clauses[clause][1],&clauses[clause][3]);
				}
				else {
					printf("error_assign_var_value_false2...\n");
				}					
			}
			new_var=clauses[clause][4];
			if(new_var==NONE) 
				push(clause,UNITCLAUSE_STACK);
			for(i=4;clauses[clause][i]!=NONE;i=i+2) {
				new_var=clauses[clause][i];
				if(var_state[new_var]==ACTIVE) {
					swap(&clauses[clause][0],&clauses[clause][i]);
					swap(&clauses[clause][1],&clauses[clause][i+1]);
					if(clauses[clause][1]==TRUE) 
						add_to_pos_watched_in(new_var,clause);
					else 
						add_to_neg_watched_in(new_var,clause);
					memory_clauses[memory_clauses_pointer].clause=TRUE;
					SIZE--;
					if(pos_watched_in[var]==memory_clauses_pointer) {
						pre_memory_clauses_pointer=pos_watched_in[var];
						pos_watched_in[var]=memory_clauses[memory_clauses_pointer].next;						
					}else {
						memory_clauses[pre_memory_clauses_pointer].next=memory_clauses[memory_clauses_pointer].next;
						memory_clauses_pointer=pre_memory_clauses_pointer;
					}
					break;
				}
			}
			if(clauses[clause][i]==NONE) {
				temp_var=clauses[clause][2];
				if(var_state[temp_var]==PASSIVE) {
#if CHECK_ERROR
					if(clauses[clause][3]==var_value[temp_var])
						printf("error_assign_var_value_false3...\n");
#endif
					clause_learning(-clause,var);
					return NONE;
				}else
					push(clause,UNITCLAUSE_STACK);
			}
		}
		pre_memory_clauses_pointer=memory_clauses_pointer;
	}
	return TRUE;
}
	
void clause_learning(int contradiction,int reason) {
	int i,last_reason,last_var;
	if(++NB_CLAUSES==tab_clause_size) {
		printf("overflow of max clause number...\n");
		exit(-1);
	}
	init_contradiction_clause(contradiction,reason);
#if CHECK_ERROR
	if(CONTRADICTION_CLAUSE_UP_STACK_fill_pointer<=1) 
		printf("error_init_contradiction_clause_clause_learning...\n");
#endif 
	do {
		last_var=find_last_var();
		last_reason=var_reason[last_var];
		add_new_reason(last_var,last_reason);
	}while(CONTRADICTION_CLAUSE_UP_STACK_fill_pointer>1);
#if CHECK_ERROR
	if(CONTRADICTION_CLAUSE_UP_STACK_fill_pointer!=1) {
		printf("error_clause_learning...\n");
	}
#endif
	add_to_learned_clauses();
	add_to_watched_clauses();	
	for(i=0;i<CONTRADICTION_CLAUSE_UP_STACK_fill_pointer;i++)
		var_is_in[CONTRADICTION_CLAUSE_UP_STACK[i]]=FALSE;
	for(i=0;i<CONTRADICTION_CLAUSE_DOWN_STACK_fill_pointer;i++)
		var_is_in[CONTRADICTION_CLAUSE_DOWN_STACK[i]]=FALSE;
	CONTRADICTION_CLAUSE_UP_STACK_fill_pointer=0;
	CONTRADICTION_CLAUSE_DOWN_STACK_fill_pointer=0;
}

int get_active_memory_clauses(void) {
	int counter=0;
	for(counter=0;counter<MEMORY_SIZE;counter++) {		
		if(++memory_clauses_fill_pointer==MEMORY_SIZE)
			memory_clauses_fill_pointer=MEMORY_SIZE-memory_clauses_fill_pointer;
		if(memory_clauses[memory_clauses_fill_pointer].clause==TRUE) {
			SIZE++;
			return TRUE;
		}
	}
	return NONE;
}

void add_to_pos_in(int var) {
	if(get_active_memory_clauses()==NONE) {
		printf("overflow_memory...\n");
		exit(-1);
	}
	memory_clauses[memory_clauses_fill_pointer].clause=NB_CLAUSES;
	memory_clauses[memory_clauses_fill_pointer].next=pos_in[var];
	pos_in[var]=memory_clauses_fill_pointer;
}

void add_to_neg_in(int var) {
	if(get_active_memory_clauses()==NONE) {
		printf("overflow_memory...\n");
		exit(-1);
	}
	memory_clauses[memory_clauses_fill_pointer].clause=NB_CLAUSES;
	memory_clauses[memory_clauses_fill_pointer].next=neg_in[var];
	neg_in[var]=memory_clauses_fill_pointer;
}

void add_to_pos_watched_in(int var,int clause) {
	if(get_active_memory_clauses()==NONE) {
		printf("overflow_memory...\n");
		exit(-1);
	}
	memory_clauses[memory_clauses_fill_pointer].clause=clause;
	memory_clauses[memory_clauses_fill_pointer].next=pos_watched_in[var];
	pos_watched_in[var]=memory_clauses_fill_pointer;


}

void add_to_neg_watched_in(int var,int clause) {
	if(get_active_memory_clauses()==NONE) {
		printf("overflow_memory...\n");
		exit(-1);
	}
	memory_clauses[memory_clauses_fill_pointer].clause=clause;
	memory_clauses[memory_clauses_fill_pointer].next=neg_watched_in[var];
	neg_watched_in[var]=memory_clauses_fill_pointer;
}

void add_to_learned_clauses(void) {
	int i,num_var,var,max_level,max_level_fill_pointer,level_is_in[tab_node_size];
	for(i=0,max_level=0,max_level_fill_pointer=0;i<CONTRADICTION_CLAUSE_DOWN_STACK_fill_pointer;i++) {
		var=CONTRADICTION_CLAUSE_DOWN_STACK[i];
		if(var_assign_level[var]>max_level) {
			max_level=var_assign_level[var];
			max_level_fill_pointer=i;
		}
	}
	BACK_LEVEL=max_level;
	swap(&CONTRADICTION_CLAUSE_DOWN_STACK[max_level_fill_pointer],&CONTRADICTION_CLAUSE_DOWN_STACK[0]);
	num_var=CONTRADICTION_CLAUSE_UP_STACK_fill_pointer+CONTRADICTION_CLAUSE_DOWN_STACK_fill_pointer;
	if(MAX_CLAUSE_LENGTH<num_var)
		MAX_CLAUSE_LENGTH=num_var;
	if(MIN_CLAUSE_LENGTH>num_var)
		MIN_CLAUSE_LENGTH=num_var;
	AVR_CLAUSE_LENGTH+=num_var;
	clauses[NB_CLAUSES]=(int *)malloc((2*num_var+1)*sizeof(int));
	var=CONTRADICTION_CLAUSE_UP_STACK[0];
	clauses[NB_CLAUSES][0]=var;
	if(var_value[var]==TRUE) {
		clauses[NB_CLAUSES][1]=FALSE;
		add_to_neg_in(var);
	}else {
		clauses[NB_CLAUSES][1]=TRUE;
		add_to_pos_in(var);
	}
	for(i=2;i<2*num_var;i=i+2) {
		var=CONTRADICTION_CLAUSE_DOWN_STACK[i/2-1];
		clauses[NB_CLAUSES][i]=var;
		if(var_value[var]==TRUE) {
			clauses[NB_CLAUSES][i+1]=FALSE;
			add_to_neg_in(var);
		}else { 
			clauses[NB_CLAUSES][i+1]=TRUE;
			add_to_pos_in(var);
		}
	}
	clauses[NB_CLAUSES][i]=NONE;
	clause_state[NB_CLAUSES]=ACTIVE;
	clause_delete_state[NB_CLAUSES]=TRUE;
	for(i=1;i<=NB_NODE;i++)
		level_is_in[i]=FALSE;
	for(i=0;i<CONTRADICTION_CLAUSE_DOWN_STACK_fill_pointer;i++) {
		if(level_is_in[var_assign_level[CONTRADICTION_CLAUSE_DOWN_STACK[i]]]==FALSE) {
			level_is_in[var_assign_level[CONTRADICTION_CLAUSE_DOWN_STACK[i]]]=TRUE;
			clause_nb_level[NB_CLAUSES]++;	
		}
	}
	clause_nb_level[NB_CLAUSES]++;
	clause_nb_level[NB_CLAUSES]=LEVEL-clause_nb_level[NB_CLAUSES];
	clause_nb_var[NB_CLAUSES]=num_var;
#if CHECK_ERROR
	check_consistency_learned_clause();
#endif
}

#if CHECK_ERROR
void check_consistency_learned_clause(void) {
	int i,*clause,var;
	clause=clauses[NB_CLAUSES];
	for(i=0;clause[i]!=NONE;i=i+2) {
		var=clause[i];
		if(var_state[var]==ACTIVE)
			printf("error_check_consistency_learned_clause...\n");
	}
}
#endif

void add_to_watched_clauses(void) {
	int i,var;
	for(i=0;i<4;i=i+2) {
		var=clauses[NB_CLAUSES][i];
		if(var!=NONE) {
			if(var_value[var]==TRUE) 
				add_to_neg_watched_in(var,NB_CLAUSES);
			else 
				add_to_pos_watched_in(var,NB_CLAUSES);	
		}
	}
} 

void init_contradiction_clause(int contradiction,int reason) {	
	int i,var,*clause,reason_var;
	if(contradiction>0) {
		for(i=0;i<NB_VALUE;i++) {
			var=from_node_value_to_var(contradiction,i);
			reason_var=var_reason[var];
#if CHECK_ERROR
			if(var_state[var]==ACTIVE)
				printf("error_init_contradiction_clause1...\n");
#endif
			if((var_assign_level[var]==LEVEL) && (var_value[var]==TRUE)) {
				push(var,CONTRADICTION_CLAUSE_UP_STACK);
				var_is_in[var]=TRUE;
#if CHECK_ERROR
				if(reason<0)
					printf("error_init_contradiction_clause2...\n");
#endif
				push(reason,CONTRADICTION_CLAUSE_UP_STACK);
				var_is_in[reason]=TRUE;
				return ;
			}
		}
		for(i=0;i<NB_VALUE;i++) {
			var=from_node_value_to_var(contradiction,i);
		    if(var_assign_level[var]==LEVEL) {
				push(var,CONTRADICTION_CLAUSE_UP_STACK);
				var_is_in[var]=TRUE;
			}else if(var_assign_level[var]<LEVEL) {
				push(var,CONTRADICTION_CLAUSE_DOWN_STACK);
				var_is_in[var]=TRUE;
			}else {
				printf("error_init_contradiction_clause1...\n");
			}
		}
	}else {
		NB_CLAUSE_UNSATISFIED++;
		clause=clauses[-contradiction];
		for(i=0;clause[i]!=NONE;i=i+2) {
			var=clause[i];
			if(var_assign_level[var]==LEVEL) {
				push(var,CONTRADICTION_CLAUSE_UP_STACK);
				var_is_in[var]=TRUE;
			}else if(var_assign_level[var]<LEVEL) {
				push(var,CONTRADICTION_CLAUSE_DOWN_STACK);
				var_is_in[var]=TRUE;
			}else 
				printf("error_init_contradiction_clause2...\n");
		}
	}
}

void add_new_reason(int last_var,int last_reason) {
	int i,node,value,new_reason_var,*clause;
	if(last_reason==UP) {
		from_var_to_node_value(last_var,&node,&value);
		for(i=0;i<NB_VALUE;i++) {
			if(i!=value) {
				new_reason_var=from_node_value_to_var(node,i);
				if(var_is_in[new_reason_var]==FALSE){
					if(var_assign_level[new_reason_var]==LEVEL) {
						push(new_reason_var,CONTRADICTION_CLAUSE_UP_STACK);
						var_is_in[new_reason_var]=TRUE;
					}else if(var_assign_level[new_reason_var]<LEVEL) {
						push(new_reason_var,CONTRADICTION_CLAUSE_DOWN_STACK);
						var_is_in[new_reason_var]=TRUE;
					}else {
						printf("error_add_new_reason_UP...\n");
					}
				}
			}
		}
	}else if(last_reason>0) {
		if(var_is_in[last_reason]==FALSE) {
			if(var_assign_level[last_reason]==LEVEL) {
				push(last_reason,CONTRADICTION_CLAUSE_UP_STACK);
				var_is_in[last_reason]=TRUE;
			}else if(var_assign_level[last_reason]<LEVEL) {
				push(last_reason,CONTRADICTION_CLAUSE_DOWN_STACK);
				var_is_in[last_reason]=TRUE;
			}else {
				printf("error_add_new_reason_VAR...\n");
			}			
		}
	}else if(last_reason==SYMMETRY) {
		for(i=0;i<CONTRADICTION_CLAUSE_UP_STACK_fill_pointer;i++)
			var_is_in[CONTRADICTION_CLAUSE_UP_STACK[i]]=FALSE;
		CONTRADICTION_CLAUSE_UP_STACK_fill_pointer=0;
		for(i=0;i<CONTRADICTION_CLAUSE_DOWN_STACK_fill_pointer;i++)
			var_is_in[CONTRADICTION_CLAUSE_DOWN_STACK[i]]=FALSE;
		CONTRADICTION_CLAUSE_DOWN_STACK_fill_pointer=0;
		push(VAR_STACK[LEVEL-1],CONTRADICTION_CLAUSE_UP_STACK);
		for(i=0;i<VAR_STACK_fill_pointer-1;i++)
			push(VAR_STACK[i],CONTRADICTION_CLAUSE_DOWN_STACK);
	}else {
		last_reason=-last_reason;
		clause=clauses[last_reason];
		for(i=0;clause[i]!=NONE;i=i+2) {
			new_reason_var=clause[i];
			if((new_reason_var!=last_var) && (var_is_in[new_reason_var]==FALSE)) {
				if(var_assign_level[new_reason_var]==LEVEL) {
					push(new_reason_var,CONTRADICTION_CLAUSE_UP_STACK);
					var_is_in[new_reason_var]=TRUE;
				}else if(var_assign_level[new_reason_var]<LEVEL) {
					push(new_reason_var,CONTRADICTION_CLAUSE_DOWN_STACK);
					var_is_in[new_reason_var]=TRUE;
				}else {
					printf("error_add_new_CLAUSE...\n");
				}
			}
		}
	}
}

int find_last_var(void) {
	int i,var,last_var,last_var_fill_pointer;
	last_var=CONTRADICTION_CLAUSE_UP_STACK[0];
	last_var_fill_pointer=0;
	for(i=0;i<CONTRADICTION_CLAUSE_UP_STACK_fill_pointer;i++) {
		var=CONTRADICTION_CLAUSE_UP_STACK[i];
		if(var_assign_time[var]>var_assign_time[last_var]) {
		   last_var=var;
		   last_var_fill_pointer=i;
		}
	}
	CONTRADICTION_CLAUSE_UP_STACK_fill_pointer--;
	var_is_in[last_var]=FALSE;
	for(i=last_var_fill_pointer;i<CONTRADICTION_CLAUSE_UP_STACK_fill_pointer;i++) {
		CONTRADICTION_CLAUSE_UP_STACK[i]=CONTRADICTION_CLAUSE_UP_STACK[i+1];
	}
	return last_var;
} 

void delete_clause(int clause) {
	int i,memory_clauses_pointer,pre_memory_clauses_pointer,temp_clause,var,var_form;
	for(i=0;clauses[clause][i]!=NONE;i=i+2) {
		var=clauses[clause][i];
		var_form=clauses[clause][i+1];
		if(var_form==TRUE) {
			pre_memory_clauses_pointer=pos_in[var];
			for(memory_clauses_pointer=pos_in[var];memory_clauses[memory_clauses_pointer].clause!=NONE;
			memory_clauses_pointer=memory_clauses[memory_clauses_pointer].next) {
				temp_clause=memory_clauses[memory_clauses_pointer].clause;
				if(temp_clause==clause) {
					SIZE--;
					if(pos_in[var]==memory_clauses_pointer) 
						pos_in[var]=memory_clauses[memory_clauses_pointer].next;
					else 
						memory_clauses[pre_memory_clauses_pointer].next=memory_clauses[memory_clauses_pointer].next;
					memory_clauses[memory_clauses_pointer].clause=TRUE;
					break;
				}
				pre_memory_clauses_pointer=memory_clauses_pointer;
			}
			if(i<4) {
				pre_memory_clauses_pointer=pos_watched_in[var];
				for(memory_clauses_pointer=pos_watched_in[var];memory_clauses[memory_clauses_pointer].clause!=NONE;
				memory_clauses_pointer=memory_clauses[memory_clauses_pointer].next) {
					temp_clause=memory_clauses[memory_clauses_pointer].clause;
					if(temp_clause==clause) {
						SIZE--;
						if(pos_watched_in[var]==memory_clauses_pointer) 
							pos_watched_in[var]=memory_clauses[memory_clauses_pointer].next;
						else 
							memory_clauses[pre_memory_clauses_pointer].next=memory_clauses[memory_clauses_pointer].next;
						memory_clauses[memory_clauses_pointer].clause=TRUE;
						break;
					}
					pre_memory_clauses_pointer=memory_clauses_pointer;
				}
			}
		}else {
			pre_memory_clauses_pointer=neg_in[var];
			for(memory_clauses_pointer=neg_in[var];memory_clauses[memory_clauses_pointer].clause!=NONE;
			memory_clauses_pointer=memory_clauses[memory_clauses_pointer].next) {
				temp_clause=memory_clauses[memory_clauses_pointer].clause;
				if(temp_clause==clause) {
					SIZE--;
					if(neg_in[var]==memory_clauses_pointer) 
						neg_in[var]=memory_clauses[memory_clauses_pointer].next;
					else 
						memory_clauses[pre_memory_clauses_pointer].next=memory_clauses[memory_clauses_pointer].next;
					memory_clauses[memory_clauses_pointer].clause=TRUE;
					break;
				}
				pre_memory_clauses_pointer=memory_clauses_pointer;
			}
			if(i<4) {
				pre_memory_clauses_pointer=neg_watched_in[var];
				for(memory_clauses_pointer=neg_watched_in[var];memory_clauses[memory_clauses_pointer].clause!=NONE;
				memory_clauses_pointer=memory_clauses[memory_clauses_pointer].next) {
					temp_clause=memory_clauses[memory_clauses_pointer].clause;
					if(temp_clause==clause) {
						SIZE--;
						if(neg_watched_in[var]==memory_clauses_pointer) 
							neg_watched_in[var]=memory_clauses[memory_clauses_pointer].next;
						else 
							memory_clauses[pre_memory_clauses_pointer].next=memory_clauses[memory_clauses_pointer].next;
						memory_clauses[memory_clauses_pointer].clause=TRUE;
						break;
					}
					pre_memory_clauses_pointer=memory_clauses_pointer;
				}
			}
		}
	}
	free(clauses[clause]);
	clauses[clause]=NULL;
	NB_DELETE_CLAUSES++;
}

int my_cmp(const void *a,const void *b) {
	double temp1,temp2;
	temp1=(*(CANDIDATE_CLAUSE *)a).clause_score;
	temp2=(*(CANDIDATE_CLAUSE *)b).clause_score;
	if(temp1>temp2)
		return 1;
	else if(temp1<temp2)
		return -1;
	else 
		return 0;
}

void manage_clauses(void) {
	int i,j,k,num,clause,counter;
	for(i=(NB_MANAGE_CLAUSES-1)*MANAGE_TIME+3,num=0;i<NB_MANAGE_CLAUSES*MANAGE_TIME+3;i++) {
		CANDIDATE_CLAUSES1[num].clause_score=clause_nb_level[i]*1.0/clause_nb_var[i];
		CANDIDATE_CLAUSES1[num++].clause_index=i;
	}
	qsort(CANDIDATE_CLAUSES1,num,sizeof(CANDIDATE_CLAUSES1[0]),my_cmp);
	if(NB_MANAGE_CLAUSES==1) {
		for(i=0,j=0,counter=0;i<MANAGE_TIME;i++) {
			clause=CANDIDATE_CLAUSES1[i].clause_index;
			if((clause_delete_state[clause]==TRUE) && (counter<DELETE_RATE*MANAGE_TIME)) {
				delete_clause(clause);
				counter++;
			}else {
				if(clause_delete_state[clause]==TRUE) {
					CANDIDATE_CLAUSES2[j].clause_index=CANDIDATE_CLAUSES1[i].clause_index;
					CANDIDATE_CLAUSES2[j++].clause_score=CANDIDATE_CLAUSES1[i].clause_score;
				}
			}
		}
		CANDIDATE_CLAUSES2[j].clause_index=NONE;
		CANDIDATE_CLAUSES2[j].clause_score=NONE;
	}else {
		for(i=0,j=0,k=0;(CANDIDATE_CLAUSES2[k].clause_index!=NONE) && (j<MANAGE_TIME);i++) {
			if(CANDIDATE_CLAUSES1[j].clause_score>=CANDIDATE_CLAUSES2[k].clause_score) {
				remained_clauses[i]=CANDIDATE_CLAUSES2[k++].clause_index;
			}else {
				remained_clauses[i]=CANDIDATE_CLAUSES1[j++].clause_index;
			}
		}
		if(j>=MANAGE_TIME) {
			while(CANDIDATE_CLAUSES2[k].clause_index!=NONE)
				remained_clauses[i++]=CANDIDATE_CLAUSES2[k++].clause_index;
		}else {
			while(j<MANAGE_TIME)
				remained_clauses[i++]=CANDIDATE_CLAUSES1[j++].clause_index;
		}
		for(k=0,counter=0,j=0;k<i;k++) {
			clause=remained_clauses[k];
			if((clause_delete_state[clause]==TRUE) && (counter<MANAGE_TIME)) {
				delete_clause(clause);
				counter++;
			}else {
				if(clause_delete_state[clause]==TRUE) {
					CANDIDATE_CLAUSES2[j].clause_index=clause;
					CANDIDATE_CLAUSES2[j++].clause_score=clause_nb_level[clause]*1.0/clause_nb_var[clause];
				}
			}
		}
		CANDIDATE_CLAUSES2[j].clause_index=NONE;
		CANDIDATE_CLAUSES2[j].clause_score=NONE;
	}
	NB_MANAGE_CLAUSES++;
}

void restart(void) {
	int i,j;
	SEED++;
	NB_RESTART++;
	TIME=0,LEVEL=0;
	for(i=1;i<=NB_NODE;i++) {
		node_state[i]=ACTIVE;
		node_nb_value[i]=NB_VALUE;
		branching_node[i]=FALSE;
	}
	for(i=0;i<NB_VALUE;i++) {
		symmetry[i]=TRUE;
	}
	for(i=1;i<=NB_NODE;i++) {
		for(j=0;j<NB_VALUE;j++) {
			node_value_state[i][j]=ACTIVE;
			var_state[from_node_value_to_var(i,j)]=ACTIVE;
		}
	}
	for(i=3;i<=NB_CLAUSES;i++) {
		clause_state[i]=ACTIVE;
	}
	NODE_STACK_fill_pointer=0;
	NODE_CHANGE_STACK_fill_pointer=0;
	broken_symmetry_stack_fill_pointer=0;
	VAR_STACK_fill_pointer=0;
	VAR_CHANGE_STACK_fill_pointer=0;
	CLAUSE_STATE_CHANGE_STACK_fill_pointer=0;
	NB_CLAUSES_LAST_RESTART=NB_CLAUSES;
	printf("NB_CLAUSES= %d    \tNB_MANAGE_CLAUSES= %d    \tNB_DELETE_CLAUSES= %d\n",NB_CLAUSES,NB_MANAGE_CLAUSES,NB_DELETE_CLAUSES);
}

int luby(int i) {
	int power=2,k=1;
	while(power<(i+1)) {
		k++;
		power*=2;
	}
	if(power==(i+1))
		return power/2;
	return luby(i-(power/2)+1);
}

float my_pow(int i,int j) {
	float result=1.0;
	if(j==0)
		return 1;
	while(--j>0)
		result=result*j;
	return result;
}

int search_by_dom_deg(void) {
	int node,value,var;
	if(unitnode_propagation()==NONE)
		return FALSE;
	do {
#if CHECK_ERROR
//for consistency
		check_consistency_choose_node();
//consistency
#endif
		if(NODE_STACK_fill_pointer<NB_NODE) {
			if(NB_CLAUSES>NB_MANAGE_CLAUSES*MANAGE_TIME+1)
				manage_clauses();
			/*pow restart*/
			//if((NB_CLAUSES-NB_CLAUSES_LAST_RESTART)>=RESTART_TIME*my_pow(1.5,NB_RESTART))
			//	restart();
			/*luby restart*/
			//if((NB_CLAUSES-NB_CLAUSES_LAST_RESTART)>=luby(NB_RESTART)*RESTART_TIME)
			//	restart();
			//node=choose_node_easily();
			node=choose_node_dom_deg();
			//node=choose_node_dom_deg_last_time();
			//node=choose_node_dom_deg_seed();
			//node=choose_node_randomly();
			value=get_active_value(node);
			trace_branch_state(node,value);
#if CHECK_ERROR
			if(node_nb_value[node]<1)
				printf("error_choose_node_search...\n");
#endif
			var=from_node_value_to_var(node,value);
			branching_node[node]=TRUE;	
			var_reason[var]=DECISION;
			push(var,VAR_STACK);
			LEVEL++;
			//save all the status(including the nodes,variables and the clauses) before a new assigning 
			saved_node_change_stack[node]=NODE_CHANGE_STACK_fill_pointer;
			saved_broken_symmetry_stack[node]=broken_symmetry_stack_fill_pointer;
			saved_var_change_stack[node]=VAR_CHANGE_STACK_fill_pointer;
			saved_clause_state_change_stack[node]=CLAUSE_STATE_CHANGE_STACK_fill_pointer;
			if((value==NONE) || (assign_value(node,value)==NONE)) {	//choosing a new node may lead to a contradiction 
				if(intelligent_backtracking()==FALSE)				//because of the learned clauses
					return FALSE;
			}
			while((NODE_STACK_fill_pointer>0) && (unitpropagation()==NONE)) 
				if(intelligent_backtracking()==FALSE)
					return FALSE;
		}else 
			return TRUE;
	}while(NODE_STACK_fill_pointer!=0);
	return FALSE;
}

int remove_symmetry(int node,int value) {
	int i;
	for(i=0;i<NB_VALUE;i++) {
		if((i!=value) && (node_value_state[node][i]==ACTIVE) && (symmetry[i]==TRUE)) {	
			node_value_state[node][i]=PASSIVE;
			push(node,NODE_CHANGE_STACK); 
			push(i,NODE_CHANGE_STACK);
			node_nb_value[node]--;
			if(assign_var_value_false(from_node_value_to_var(node,i),SYMMETRY)==NONE)
				return NONE;
		}
	}
	return TRUE;
}

#if CHECK_ERROR 
int node_nb_eliminated_value[tab_node_size];

void check_consistency_choose_node(void) {
	int i,j,nb_passive_node=0,nb_passive_value,nb_neg_var;
	int var,node,value,temp_var,temp_node,temp_value;
	int reason_var,*reason_clause,reason_clause_var,temp_clause;
	// all passive nodes should be in NODE_STACK and all nodes in NODE_STACK should be PASSIVE
	for(i=1;i<=NB_NODE;i++) {
		if(node_state[i]==PASSIVE) 
			nb_passive_node++;
	}
	for(i=0;i<NODE_STACK_fill_pointer;i++) 
		if(node_state[NODE_STACK[i]]==ACTIVE)
			printf("error_check_consistency1...\n");
	if(nb_passive_node!=NODE_STACK_fill_pointer)
		printf("error_check_consistency_choose_node1...\n");
	//all eliminated value should be passive and should be in NODE_CHANGE_STACK
	//the number of eliminated values plus the number of remaining values
	//of a node should be the total number of values (NB_VALUE)
	for(i=1;i<=NB_NODE;i++) {
		node_nb_eliminated_value[i]=0;
	}
	for(i=0;i<NODE_CHANGE_STACK_fill_pointer;i=i+2) {
		if(node_value_state[NODE_CHANGE_STACK[i]][NODE_CHANGE_STACK[i+1]]==ACTIVE)
			printf("error_check_consistency_choose_node2...\n");
		node_nb_eliminated_value[NODE_CHANGE_STACK[i]]++;
	}
	for(i=1;i<=NB_NODE;i++) {
		nb_passive_value=0;
		for(j=0;j<NB_VALUE;j++) {
			if(node_value_state[i][j]==PASSIVE) 
			nb_passive_value++;
		}
		if((nb_passive_value!=node_nb_eliminated_value[i]) || (nb_passive_value+node_nb_value[i])!=NB_VALUE)
			printf("error_check_consistency_choose_node3...\n");
	}
	if(LEVEL) {
		var=VAR_STACK[LEVEL-1];
		from_var_to_node_value(var,&node,&value);
		nb_neg_var=0;
		for(i=VAR_CHANGE_STACK_fill_pointer-1;i>=saved_var_change_stack[node];i--) {
			temp_var=VAR_CHANGE_STACK[i];
			from_var_to_node_value(temp_var,&temp_node,&temp_value);
			if(var_state[temp_var]==ACTIVE)
				printf("error_check_consistency: var %d is ACTIVE.\n",temp_var);
			if(var_assign_level[temp_var]!=LEVEL) 
				printf("error_check_consistency: var %d (in LEVEL %d) is assigned in LEVEL %d.\n",temp_var,LEVEL,
				        var_assign_level[temp_var]);
			reason_var=var_reason[temp_var];
			if(reason_var) {
				if(reason_var>0) {
					if(var_assign_time[reason_var]>=var_assign_time[temp_var]) 
						printf("error_check_consistency: var %d is assigned earlier than its reason %d.\n",
							    temp_var,reason_var);
				}else if(reason_var<SYMMETRY){
					reason_clause=clauses[-reason_var];
					for(j=0;reason_clause[j]!=NONE;j=j+2) {
						reason_clause_var=reason_clause[j];
						if(reason_clause_var!=temp_var) {
							if(var_assign_time[reason_clause_var]>=var_assign_time[temp_var])
								printf("error_check_consistency: var %d is assigned earlier than its reason_clause %d var %d.\n",
								        temp_var,reason_var,reason_clause_var);
						}
					}
				}
			}
			if((node_state[temp_node]==PASSIVE) && (node_value[temp_node]==temp_value)) {
				if(branching_node[temp_node]==TRUE) {
					if(temp_var!=VAR_STACK[LEVEL-1])
						printf("error_check_consistency: var %d is not a branching node.\n",temp_var);
				}
				for(j=LEVEL-1;j<NODE_STACK_fill_pointer;j++) {
					if(NODE_STACK[j]==temp_node)
						break;
				}
				if(j>=NODE_STACK_fill_pointer)
					printf("error_check_consistency: positive var %d (node %d) is not in NODE_STACK.\n",temp_var,temp_node);
			}else {
				if(temp_node!=node)
					nb_neg_var++;
			}
		}
		for(i=saved_node_change_stack[node];i<NODE_CHANGE_STACK_fill_pointer;i=i+2) {
			if(NODE_CHANGE_STACK[i]!=node)
				nb_neg_var--;
		}
		if(nb_neg_var)
			printf("error_check_consistency: %d more negative litteries in VAR_CHANGE_STACK.\n",nb_neg_var);
		for(i=saved_clause_state_change_stack[node];i<CLAUSE_STATE_CHANGE_STACK_fill_pointer;i++) {
			temp_clause=CLAUSE_STATE_CHANGE_STACK[i];
			if(clause_state[temp_clause]==ACTIVE)
				printf("error_check_consistency: clause %d is ACTIVE.\n",temp_clause);
		}
	}
}
#endif

void init(void) {
	TIME=0,LEVEL=0,BACK_LEVEL=0,SIZE=0,memory_clauses_fill_pointer=-1;	
	NB_BACK=0,NB_UNIT=0,NB_BRANCHE=0;
	NB_CLAUSES=2,NB_CLAUSE_USED=0,NB_CLAUSE_UNSATISFIED=0;
	NB_RESTART=0,NB_DELETE_CLAUSES=0,NB_MANAGE_CLAUSES=1;
	MAX_CLAUSE_LENGTH=0,MIN_CLAUSE_LENGTH=NB_NODE*NB_VALUE,AVR_CLAUSE_LENGTH=0;
}

int choose_node_randomly(void) {
	int i;
	NB_BRANCHE++;
	do {
		i=rand()%NB_NODE+1;
	}while(node_state[i]==PASSIVE);
	return i;
}

int choose_node_easily(void) {
	int i;
	NB_BRANCHE++;
	for(i=1;i<=NB_NODE;i++) {
		if(node_state[i]==ACTIVE)
			return i;
	}
	return FALSE;
}

int choose_by_degree(void) {	
	int max_degree,nb_degree,*neibors,neibor,chosen_node=FALSE,node,i;
	max_degree=-1;
	for(i=0;i<CANDIDATE_NODE_STACK1_fill_pointer;i++) {
		node=CANDIDATE_NODE_STACK1[i]; 
		nb_degree=0;
		neibors=node_neibors[node];
		for(neibor=*neibors;neibor!=NONE;neibor=*(++neibors)) {		
			if(node_state[neibor]==ACTIVE)	
				nb_degree++;
		}
		if(nb_degree>max_degree) {
			max_degree=nb_degree;
			chosen_node=node;
		}
	}
	return chosen_node;
} 

int choose_by_degree_seed(void) {	
	int max_degree,nb_degree,*neibors,neibor,chosen_node=FALSE,node,i;
	max_degree=-1;
	srand(SEED);
	CANDIDATE_NODE_STACK2_fill_pointer=0;
	for(i=0;i<CANDIDATE_NODE_STACK1_fill_pointer;i++) {
		node=CANDIDATE_NODE_STACK1[i]; 
		nb_degree=0;
		neibors=node_neibors[node];
		for(neibor=*neibors;neibor!=NONE;neibor=*(++neibors)) {		
			if(node_state[neibor]==ACTIVE)	
				nb_degree++;
		}
		if(nb_degree>max_degree) {
			max_degree=nb_degree;
			CANDIDATE_NODE_STACK2_fill_pointer=0;
			push(node,CANDIDATE_NODE_STACK2);
		}else if(nb_degree==max_degree) {
			push(node,CANDIDATE_NODE_STACK2);
		}
	}
	if(CANDIDATE_NODE_STACK2_fill_pointer==0)
		printf("error_choose_by_degree_seed..\n");
	else if(CANDIDATE_NODE_STACK2_fill_pointer==1)
		chosen_node=CANDIDATE_NODE_STACK2[0];
	else 
		chosen_node=CANDIDATE_NODE_STACK2[rand()%CANDIDATE_NODE_STACK2_fill_pointer];
	return chosen_node;
} 

int choose_node_dom_deg_seed(void) {
	int chosen_node;
	NB_BRANCHE++;
	choose_candidates();
	if(CANDIDATE_NODE_STACK1_fill_pointer==0)
		printf("error_choose_node_dom_deg...\n");
	else if(CANDIDATE_NODE_STACK1_fill_pointer==1)
		chosen_node=CANDIDATE_NODE_STACK1[0];
	else 	
		chosen_node=choose_by_degree_seed();
	return chosen_node;
}

int choose_node_dom_deg(void) {
	int chosen_node;
	NB_BRANCHE++;
	choose_candidates();
	if(CANDIDATE_NODE_STACK1_fill_pointer==0)
		printf("error_choose_node_dom_deg...\n");
	else if(CANDIDATE_NODE_STACK1_fill_pointer==1)
		chosen_node=CANDIDATE_NODE_STACK1[0];
	else 	
		chosen_node=choose_by_degree();
	return chosen_node;
}

int choose_node_dom_deg_last_time(void) {
	NB_BRANCHE++;
	int max_degree,nb_degree,*neibors,neibor;
	int i,j,node;
	max_degree=-1;
	choose_candidates();
	CANDIDATE_NODE_STACK2_fill_pointer=0;
	for(i=0;i<CANDIDATE_NODE_STACK1_fill_pointer;i++) {
		node=CANDIDATE_NODE_STACK1[i]; 
		nb_degree=0;
		neibors=node_neibors[node];
		for(neibor=*neibors;neibor!=NONE;neibor=*(++neibors)) {		
			if(node_state[neibor]==ACTIVE)	
				nb_degree++;
		}
		if(nb_degree>max_degree) {
			max_degree=nb_degree;
			CANDIDATE_NODE_STACK2_fill_pointer=0;
			push(CANDIDATE_NODE_STACK1[i],CANDIDATE_NODE_STACK2);
		}else if(nb_degree==max_degree) 
			push(CANDIDATE_NODE_STACK1[i],CANDIDATE_NODE_STACK2);
	}
	if(CANDIDATE_NODE_STACK2_fill_pointer<1)
		printf("error_choose_by_deg_last_time...\n");
	else if(CANDIDATE_NODE_STACK2_fill_pointer==1)
		return CANDIDATE_NODE_STACK2[0];
	else {
		for(i=NODE_CHANGE_STACK_fill_pointer-2;i>=0;i=i-2) {
			node=NODE_CHANGE_STACK[i];
			for(j=0;j<CANDIDATE_NODE_STACK2_fill_pointer;j++) {
				if(node==CANDIDATE_NODE_STACK2[j])
					return node;
			}
		}
	}
	return CANDIDATE_NODE_STACK2[0];
}

void choose_candidates(void) {		
	int i,min_nb_value;
	min_nb_value=NB_VALUE+1; 
	CANDIDATE_NODE_STACK1_fill_pointer=0;
	for(i=1;i<=NB_NODE;i++) {	
		if(node_state[i]==ACTIVE) {	
			if(node_nb_value[i]<min_nb_value) {	
				min_nb_value=node_nb_value[i];	
				CANDIDATE_NODE_STACK1_fill_pointer=0;
				push(i,CANDIDATE_NODE_STACK1);
			}else if(node_nb_value[i]==min_nb_value) 
				push(i,CANDIDATE_NODE_STACK1);
		}
	}
}

int count_active_actions(void) {
	int i,total=0;
	for(i=1;i<=NB_NODE;i++)
		if(node_state[i]==ACTIVE)
			total+=node_nb_value[i];
	return total;
}

int count_candidate_actions(void) {
	int i,node,total=0;
	for(i=0;i<CANDIDATE_NODE_STACK1_fill_pointer;i++) {
		node=CANDIDATE_NODE_STACK1[i];
		total+=node_nb_value[node];
	}
	return total;
}

int count_last_time_candidate_rank(void) {
	int i,j,node;
	for(i=NODE_CHANGE_STACK_fill_pointer-2;i>=0;i=i-2) {
		node=NODE_CHANGE_STACK[i];
		for(j=0;j<CANDIDATE_NODE_STACK2_fill_pointer;j++)
			if(node==CANDIDATE_NODE_STACK2[j])
				return j;
	}
	return 0;
}

int count_dsatur_plus_ties(void) {
	int i,node,neibor,nb_degree,max_degree=-1,count=0;
	int *neibors;
	for(i=0;i<CANDIDATE_NODE_STACK1_fill_pointer;i++) {
		node=CANDIDATE_NODE_STACK1[i];
		nb_degree=0;
		neibors=node_neibors[node];
		for(neibor=*neibors;neibor!=NONE;neibor=*(++neibors))
			if(node_state[neibor]==ACTIVE)
				nb_degree++;
		if(nb_degree>max_degree) {
			max_degree=nb_degree;
			count=1;
		}else if(nb_degree==max_degree)
			count++;
	}
	return count;
}

void trace_branch_state(int chosen_node,int chosen_value) {
	int active_nodes=NB_NODE-NODE_STACK_fill_pointer;
	int active_actions=count_active_actions();
	int dsatur_actions=count_candidate_actions();
	int dsatur_plus_ties=count_dsatur_plus_ties();
	int dsatur_plus_rank=count_last_time_candidate_rank();
	if(TRACE_FP==NULL)
		return;
	if(TRACE_LIMIT>0 && TRACE_STEP>=TRACE_LIMIT) {
		printf("Trace limit reached: %d\n",TRACE_LIMIT);
		if(TRACE_FP!=NULL) {
			fclose(TRACE_FP);
			TRACE_FP=NULL;
		}
		exit(2);
	}
	fprintf(TRACE_FP,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
		TRACE_STEP++,
		LEVEL,
		active_nodes,
		active_actions,
		CANDIDATE_NODE_STACK1_fill_pointer,
		dsatur_actions,
		dsatur_plus_ties,
		dsatur_plus_rank,
		chosen_node,
		chosen_value,
		NB_UNIT,
		NB_BACK,
		NB_CLAUSES);
	fflush(TRACE_FP);
}

void trace_finish_decision(void) {
	if(TRACE_FP==NULL)
		return;
	fprintf(TRACE_FP,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
		TRACE_STEP++,
		TRACE_LEVEL,
		TRACE_ACTIVE_NODES_BEFORE,
		TRACE_ACTIVE_ACTIONS_BEFORE,
		TRACE_DSATUR_CANDIDATE_NODES,
		TRACE_DSATUR_ACTIONS,
		TRACE_DSATUR_PLUS_TIES,
		TRACE_DSATUR_PLUS_RANK,
		TRACE_CHOSEN_NODE,
		TRACE_CHOSEN_VALUE,
		TRACE_NB_UNIT_BEFORE,
		TRACE_NB_BACK_BEFORE,
		TRACE_NB_CLAUSES_BEFORE,
		TRACE_ACTIONS_AFTER_ASSIGN,
		TRACE_ACTIONS_AFTER_PROP,
		TRACE_BACK_AFTER,
		TRACE_CLAUSES_AFTER,
		count_active_actions());
	fflush(TRACE_FP);
}

void swap(int *i,int *j) {
	int temp;
	temp=*i;
	*i=*j;
	*j=temp;
}

int get_active_value(int node) {	
	int i;
	for(i=0;i<NB_VALUE;i++) 
		if(node_value_state[node][i]==ACTIVE) 
			return i;
	return NONE;
}

int main(int argc,char *argv[]) {
	int result;
#if LINUX
	long begintime,endtime,mess;
	struct tms *a_tms;
	parse_parameters(argc,argv);
#else
	clock_t begintime,endtime;
	parse_parameters(argc,argv);
#endif	
	if(HELP_FLAG==TRUE) {		
		printf("using the following parameters (the order does not matter)\n\n");
		printf("your input file\n");
		printf("-nbColors N: N is the number of colors\n");
		printf("-f N : N is the format used, N=1, DIMACS format\n");
		printf("                             N=2, format simplified by Corinne\n");
		printf("-seed SEED:\n");
		printf("-trace FILE: write per-branch trace CSV\n");
		printf("-traceLimit N: stop after N trace rows\n");
		printf("-help: the current help message\n");
    return FALSE;
	}
#if LINUX
	a_tms=(struct tms *)malloc(sizeof(struct tms));
	mess=times(a_tms);
	begintime=a_tms->tms_utime;
#else
	begintime=clock();
#endif
	if(TRACE_FILE_NAME!=NULL) {
		TRACE_FP=fopen(TRACE_FILE_NAME,"w");
		if(TRACE_FP==NULL) {
			printf("Trace file error\n");
			return FALSE;
		}
		fprintf(TRACE_FP,"step,level,active_nodes,active_actions,dsatur_candidate_nodes,dsatur_actions,dsatur_plus_ties,dsatur_plus_rank,chosen_node,chosen_value,nb_unit_before,nb_back_before,nb_clauses_before\n");
	}
	switch(build_simple_graph_instance(INPUT_FILE)) {
		case FALSE: 
			printf("Input file error\n"); 
			return FALSE;
		case TRUE:
			init();
			result=search_by_dom_deg();
			free(memory_clauses);	
			printf("%s\n",INPUT_FILE);
			if(result==TRUE) {		
				if(verify_solution()==TRUE) {
					printf("%d-Colorable, Solution verified.\n",NB_VALUE);
					print_solution(filename(INPUT_FILE),NB_VALUE);
				}else 
					printf("Solution wrong.\n");
			}else 
				printf("Not %d-colorable\n", NB_VALUE);
			printf("MANAGE TIME= %d, DELETE RATE= %2.1f\n",MANAGE_TIME,DELETE_RATE);
			printf("NB_UNIT= %d, NB_BACK= %d, NB_BRANCHE= %d, ",NB_UNIT,NB_BACK,NB_BRANCHE);
			printf("NB_DELETE_CLAUSES=%d\n",NB_DELETE_CLAUSES);
			printf("NB_CLAUSE_USED= %d, NB_CLAUSES= %d, ",NB_CLAUSE_USED,--NB_CLAUSES);
			printf("NB_CLAUSE_UNSATISFIED= %d\n",NB_CLAUSE_UNSATISFIED);
			if(NB_CLAUSES) {
				printf("MAX_CLAUSE_LENGTH= %d, MIN_CLAUSE_LENGTH= %d, ",MAX_CLAUSE_LENGTH,MIN_CLAUSE_LENGTH);
				printf("AVR_CLAUSE_LENGTH= %d\n",AVR_CLAUSE_LENGTH/NB_CLAUSES);
			}
			printf("NB_RESTART= %d, SIZE= %d, MEMORY_USED_RATE= %3.2f%%\n",NB_RESTART,SIZE,SIZE*100.0/MEMORY_SIZE);
			break;
	}
	if(TRACE_FP!=NULL) {
		fclose(TRACE_FP);
		TRACE_FP=NULL;
	}
#if LINUX
	mess=times(a_tms);
	endtime=a_tms->tms_utime;
#else
	endtime=clock();
#endif
	printf("Program terminated in %5.3f seconds.\n",((double)(endtime-begintime)/CLK_TCK));
	return TRUE;
}

my_type build_simple_graph_instance(char *input_file) {
	FILE* fp_in=fopen(input_file,"r");  
	char ch,word2[WORD_LENGTH];	
	int i,j,e,node1,node2,var;
	if(fp_in==NULL)
		return FALSE;
	if(FORMAT==1) { 
	    fscanf(fp_in,"%c",&ch);
		while(ch!='p') {
			while(ch!='\n') 
				fscanf(fp_in,"%c",&ch);  
			fscanf(fp_in,"%c",&ch);
	    }
	    fscanf(fp_in,"%s%d%d",word2,&NB_NODE,&NB_EDGE);
	}else   
		fscanf(fp_in,"%d%d",&NB_NODE,&NB_EDGE);
	for(i=0;i<NB_EDGE;i++) {
		if(FORMAT==1)
			fscanf(fp_in,"%s%d%d",word2,&edge[i][0],&edge[i][1]);
		else 
			fscanf(fp_in,"%d%d",&edge[i][0],&edge[i][1]);
		if(edge[i][0]==edge[i][1]) {
			i--;
			NB_EDGE--;
			//printf("auto edge %d over %d\n",i--,NB_EDGE--);
		}else {
			if(edge[i][0]>edge[i][1]) {	
				e=edge[i][1]; 
				edge[i][1]=edge[i][0]; 
				edge[i][0]=e;
			}
			if(edge_redundant(edge[i][0],edge[i][1],i)==TRUE) {
				i--;
				NB_EDGE--;
				//printf("edge redundant %d over %d",i--,NB_EDGE--); 
			}else {		
				nb_neibors[edge[i][0]]++;	
				nb_neibors[edge[i][1]]++;
			}
		}
	}
	fclose(fp_in);
	NODE_VALUE_TO_VAR=(int **)malloc((NB_NODE+1)*sizeof(int *));
	if(NODE_VALUE_TO_VAR==NULL)
		printf("error_malloc1...\n");
	var_state=(int *)malloc(((NB_NODE*NB_VALUE)+1)*sizeof(int));
	var_value=(int *)malloc(((NB_NODE*NB_VALUE)+1)*sizeof(int));
	var_reason=(int *)malloc(((NB_NODE*NB_VALUE)+1)*sizeof(int));
	var_is_in=(int *)malloc(((NB_NODE*NB_VALUE)+1)*sizeof(int));
	var_assign_time=(int *)malloc(((NB_NODE*NB_VALUE)+1)*sizeof(int));
	var_assign_level=(int *)malloc(((NB_NODE*NB_VALUE)+1)*sizeof(int));
	if((var_state==NULL) || (var_value==NULL) || (var_reason==NULL))
		printf("error_malloc2...\n");
	if((var_is_in==NULL) || (var_assign_time==NULL) || (var_assign_level==NULL))
		printf("error_malloc3...\n");
	pos_in=(int *)malloc(((NB_NODE*NB_VALUE)+1)*sizeof(int));
	neg_in=(int *)malloc(((NB_NODE*NB_VALUE)+1)*sizeof(int));
	pos_watched_in=(int *)malloc(((NB_NODE*NB_VALUE)+1)*sizeof(int));
	neg_watched_in=(int *)malloc(((NB_NODE*NB_VALUE)+1)*sizeof(int));
	if((pos_in==NULL) || (neg_in==NULL) || (pos_watched_in==NULL) || (neg_watched_in==NULL))
		printf("error_malloc4...\n");
	memory_clauses=(MEMORY *)malloc(MEMORY_SIZE*sizeof(MEMORY));
	if(memory_clauses==NULL)
		printf("error_malloc5...\n");
	for(i=0;i<MEMORY_SIZE;i++)
		memory_clauses[i].clause=TRUE;
	for(i=1;i<=NB_NODE;i++) {	
		node_neibors[i]=(int *)malloc((nb_neibors[i]+1)*sizeof(int));
		node_neibors[i][nb_neibors[i]]=NONE;	
		nb_neibors[i]=0;	
		node_nb_value[i]=NB_VALUE;
		node_state[i]=ACTIVE;
		node_value_state[i]=(int *)malloc(NB_VALUE*sizeof(int));
		NODE_VALUE_TO_VAR[i]=(int *)malloc(NB_VALUE*sizeof(int));
		if((node_neibors[i]==NULL) || (node_value_state[i]==NULL) || (NODE_VALUE_TO_VAR[i]==NULL))
			printf("error_malloc6...\n");
		for(j=0;j<NB_VALUE;j++) {
			var=(i-1)*NB_VALUE+j+1;
			VAR_TO_NODE_VALUE[var].node=i;
			VAR_TO_NODE_VALUE[var].value=j;
			NODE_VALUE_TO_VAR[i][j]=var;
			var_is_in[var]=FALSE;
			var_state[var]=ACTIVE;
			node_value_state[i][j]=ACTIVE;
			pos_in[var]=NONE;
			neg_in[var]=NONE;
			pos_watched_in[var]=NONE;
			neg_watched_in[var]=NONE;
		}
	}
	for(i=0;i<NB_VALUE;i++)
		symmetry[i]=TRUE;
	for(i=0;i<NB_EDGE;i++) {	
		node1=edge[i][0];    
		node2=edge[i][1]; 
		node_neibors[node1][nb_neibors[node1]++]=node2;
		node_neibors[node2][nb_neibors[node2]++]=node1;
	}
	return TRUE;
}

int from_node_value_to_var(int node,int value) {
	return NODE_VALUE_TO_VAR[node][value];
}

void from_var_to_node_value(int var,int *node,int *value) {
	*node=VAR_TO_NODE_VALUE[var].node;
	*value=VAR_TO_NODE_VALUE[var].value;
}

int edge_redundant(int node1,int node2,int nb_edges) { 
	int i;
	for(i=0;i<nb_edges;i++) {
		if(node1==edge[i][0] && node2==edge[i][1])
		return TRUE;
	}
	return FALSE;
}

int verify_solution(void) {		
	int i;
	for(i=0;i<NB_EDGE;i++) 
		if(node_value[edge[i][0]] == node_value[edge[i][1]])
			return FALSE;
	return TRUE;
}

char* filename(char *input) {
	char c,*input1;
	int nb,nb1;
	input1=input; 
	nb=0;
	for(c=*input1;c!='\0';c=*(input1+=1)) 
		if(c=='/') 
			nb++;
	input1=input; 
	nb1=0;
	for(c=*input1; c!='\0'; c=*(input1+=1)) {
		if (c=='/') 
			nb1++;
		if (nb==nb1)
			return input1+1;
	}
	return input1;
}

void print_solution(char* instance,int NB_VALUE) {
//	char sol[WORD_LENGTH];
//	FILE *fp_sol;
	int i;
//	int j,flg;
//	sprintf(sol,"solution_for_%s_%d_color",instance,NB_VALUE);
//	printf("solution verified is saved in %s file\n",sol);
//	fp_sol=fopen(sol,"w");
	for(i=1;i<=NB_NODE;i++) {
		printf("%d ",node_value[i]+1);
//		fprintf(fp_sol,"%d ",node_value[i]+1);
	}
	printf("\n");
	puts("=====================choose_order=====================\n");
	for(i=0;i<NODE_STACK_fill_pointer;i++)
		printf("%2d:%2d\t",NODE_STACK[i],node_value[NODE_STACK[i]]+1);
	printf("\n======================================================");
	printf("\n");
}

void scanone(int argc,char *argv[],int i,int *varptr) {
	if(i>=argc || sscanf(argv[i],"%i",varptr)!=1) {	
		fprintf(stderr,"Bad argument %s\n",i<argc ? argv[i] : argv[argc-1]);
		exit(-1);
	}
}

void parse_parameters(int argc,char *argv[]) {	
	int i;
	if(argc<2)		
		HELP_FLAG=TRUE;
	else {
		for(i=1;i<argc;i++) {
			if(!strcmp(argv[i],"-nbColors")) 
				scanone(argc,argv,++i,&NB_VALUE);
			else if(!strcmp(argv[i],"-f"))
				scanone(argc,argv,++i,&FORMAT);
			else if(!strcmp(argv[i],"-help"))
				HELP_FLAG=TRUE;
			else if(!strcmp(argv[i],"-seed"))
				scanone(argc,argv,++i,&SEED);
			else if(!strcmp(argv[i],"-trace"))
				TRACE_FILE_NAME=argv[++i];
			else if(!strcmp(argv[i],"-traceLimit"))
				scanone(argc,argv,++i,&TRACE_LIMIT);
			else
				INPUT_FILE=argv[i];
		}
	}
}

