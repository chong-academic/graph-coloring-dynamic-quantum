#define tab_node_size	5000
#define tab_edge_size	100000
#define tab_clause_size 8000000
#define MEMORY_SIZE		100000000
#define max_nb_value	30
#define WORD_LENGTH		100 
#define TRUE			1
#define FALSE			0
#define NONE		   -1
#define ACTIVE			1
#define PASSIVE			0
#define DECISION		0
#define UP			   -1
#define SYMMETRY	   -2
#define MANAGE_TIME		1000
#define DELETE_RATE	    0.4
#define RESTART_TIME	100

#define pop(stack) stack[--stack##_fill_pointer]
#define push(item,stack) stack[stack##_fill_pointer++]=item

typedef signed char my_type;

int **NODE_VALUE_TO_VAR;
struct {
	int node;
	int value;
}VAR_TO_NODE_VALUE[tab_node_size*max_nb_value+1];

typedef struct { 
	double clause_score;
	int clause_index;
}CANDIDATE_CLAUSE;

CANDIDATE_CLAUSE CANDIDATE_CLAUSES1[MANAGE_TIME];
CANDIDATE_CLAUSE CANDIDATE_CLAUSES2[MANAGE_TIME];
int remained_clauses[2*MANAGE_TIME];

typedef struct {
	int clause;
	int next;
}MEMORY;

MEMORY *memory_clauses;
int memory_clauses_fill_pointer;

int *node_neibors[tab_node_size];	
int node_value[tab_node_size];	
int node_state[tab_node_size];	
int *node_value_state[tab_node_size];
int node_nb_value[tab_node_size];	
int nb_neibors[tab_node_size];	
int branching_node[tab_node_size];
int edge[tab_edge_size][2];	
int symmetry[max_nb_value];

int *clauses[tab_clause_size];
int clause_state[tab_clause_size];
int clause_delete_state[tab_clause_size];
int clause_nb_level[tab_clause_size];
int clause_nb_var[tab_clause_size];

int *pos_in;
int *neg_in;
int *pos_watched_in;
int *neg_watched_in;

int *var_state;
int *var_value;
int *var_reason;
int *var_is_in;
int *var_assign_time;
int *var_assign_level;

int NODE_STACK[tab_node_size];
int NODE_STACK_fill_pointer=0;

int NODE_CHANGE_STACK[2*tab_node_size*max_nb_value];		
int NODE_CHANGE_STACK_fill_pointer=0;
int saved_node_change_stack[tab_node_size];	

int UNITNODE_STACK[tab_node_size];
int UNITNODE_STACK_fill_pointer=0;

int CANDIDATE_NODE_STACK1[tab_node_size];
int CANDIDATE_NODE_STACK1_fill_pointer=0;

int CANDIDATE_NODE_STACK2[tab_node_size];
int CANDIDATE_NODE_STACK2_fill_pointer=0;

int broken_symmetry_stack[max_nb_value];
int broken_symmetry_stack_fill_pointer=0;
int saved_broken_symmetry_stack[tab_node_size];

int VAR_STACK[tab_node_size];
int VAR_STACK_fill_pointer=0;

int VAR_CHANGE_STACK[tab_node_size*max_nb_value];
int VAR_CHANGE_STACK_fill_pointer=0;
int saved_var_change_stack[tab_node_size];

int CLAUSE_STATE_CHANGE_STACK[tab_clause_size];
int CLAUSE_STATE_CHANGE_STACK_fill_pointer=0;
int saved_clause_state_change_stack[tab_node_size*max_nb_value];

int CONTRADICTION_CLAUSE_UP_STACK[tab_node_size*max_nb_value];
int CONTRADICTION_CLAUSE_UP_STACK_fill_pointer=0;

int CONTRADICTION_CLAUSE_DOWN_STACK[tab_node_size*max_nb_value];
int CONTRADICTION_CLAUSE_DOWN_STACK_fill_pointer=0;

int UNITCLAUSE_STACK[tab_clause_size];
int UNITCLAUSE_STACK_fill_pointer=0;

int NB_VALUE,NB_NODE,NB_EDGE;
int NB_UNIT,NB_BACK,NB_BRANCHE;
int NB_CLAUSES,NB_CLAUSE_USED,NB_CLAUSE_UNSATISFIED;
int NB_RESTART,NB_DELETE_CLAUSES,NB_MANAGE_CLAUSES,NB_CLAUSES_LAST_RESTART;
int MAX_CLAUSE_LENGTH,MIN_CLAUSE_LENGTH,AVR_CLAUSE_LENGTH;
int TIME,LEVEL,BACK_LEVEL;
int HELP_FLAG=FALSE,FORMAT=1,SEED=1;
char *INPUT_FILE;
int SIZE;
	
void init(void);
void swap(int *i,int *j);
void print_solution(char *instance,int NB_VALUE);
void scanone(int argc,char *argv[],int i,int *varptr);
void parse_parameters(int argc,char *argv[]);
int edge_redundant(int node1,int node2,int nb_edges);
char *filename(char *input);
my_type build_simple_graph_instance(char *input_file);

int assign_value(int node,int value);
int assign_var_value_true(int var,int reason);
int assign_var_value_false(int var,int reason);
int unitpropagation(void);
int unitnode_propagation(void);
int unitclause_propagation(void);
int unitvar_assign_value(int unitvar,int var_value,int reason_clause);
int find_unitvar_and_varform(int *unitclause,int *unitvar,int *varform);

int intelligent_backtracking(void);
int reset_color_context(int backtracking_node);
int reset_sat_context(int backtracking_var,int backtracking_node);

void clause_learning(int contradiction,int reason);
void init_contradiction_clause(int contradiction,int reason);
int find_last_var(void);
void add_new_reason(int last_var,int last_reason);
void add_to_pos_in(int var);
void add_to_pos_watched_in(int var,int clause);
void add_to_neg_in(int var);
void add_to_neg_watched_in(int var,int clause);
void add_to_learned_clauses(void);
void add_to_watched_clauses(void);
void manage_clauses(void);
int my_cmp(const void *a,const void *b);
void restart(void);
int luby(int i);
void delete_clause(int clause);
float my_pow(int i,int j);

int search_by_dom_deg(void);
int choose_node_easily(void);
int choose_node_dom(void);
int choose_by_degree(void);
int choose_by_degree_seed(void);
int choose_node_dom_deg(void);
int choose_node_dom_deg_seed(void);
int choose_node_dom_deg_last_time(void);
void choose_candidates(void);
void check_consistency_choose_node(void);
void check_consistency_learned_clause(void);
void check_consistency_unitclause(int *unitclause);

int remove_symmetry(int node,int value);
int get_active_value(int node);
int get_active_memory_clauses(void);
int verify_solution(void);
int from_node_value_to_var(int node,int value);
void from_var_to_node_value(int var,int *node,int *value);
