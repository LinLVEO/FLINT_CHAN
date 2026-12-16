                                                           
                                                 
  
                     
                                                                       
                                                                
                                             
  
                                                      
                                                               
                                          
  
                                                            
                                   
#ifndef FLINT_SLOTMAP_H
#define FLINT_SLOTMAP_H

#include "flint.h"

                                        
enum { SLOTK_MEM = 0, SLOTK_REG = 1 };

                                               
enum {
  SF_ADDRESSED = 1u << 0,                           
  SF_AGGREGATE = 1u << 1,                    
  SF_MANAGED   = 1u << 2,                              
  SF_PARAM     = 1u << 3,        
  SF_SCRATCH   = 1u << 4,                 
  SF_REF       = 1u << 5,                   
  SF_T1ADDR    = 1u << 6,                                                             
                                                                                
                                                                 
  SF_CROSSCALL = 1u << 7,                               
  SF_WIDE      = 1u << 8,                               
  SF_MULTIBB   = 1u << 9,                                               
};
                                                        
#define SF_PINNED (SF_ADDRESSED | SF_AGGREGATE | SF_MANAGED | SF_PARAM | \
                   SF_SCRATCH | SF_REF | SF_T1ADDR | SF_CROSSCALL | SF_MULTIBB)
                                                                
                                                                  
                                                  
                                                        
                                                       
                                                            
                                                               
                                                         
                                                                           
                                                         
                                                                
#define SF_NOREG (SF_ADDRESSED | SF_AGGREGATE | SF_MANAGED | \
                  SF_SCRATCH | SF_REF | SF_T1ADDR)

                                                    
                                                                  
                                                                      
enum { BB_LABEL = 0, BB_JMP, BB_JCC, BB_CALL, BB_REASON_N };

                         
                                                                  
                                        
                                       
typedef struct {
  int slots;                 
  int addressed;        
  int crosscall;          
  int multibb;               
  int managed;                   
  int aggregate;           
  int param;           
  int scratch;          
  int candidates;                                        
  int cand_block;                                                        
                                                              
  int has_call;                                                  
  int bb;                                 
  int bb_reasons[BB_REASON_N];                                    
                  
  int reg_slots;                  
  int reloads;                            
  int spills;                          
} SlotSummary;

                                        
void slotmap_begin_function(Buf *code);                                                  
void slotmap_declare(int off, int ty, unsigned flags);                           
void slotmap_note_call(void);                                                                 
void slotmap_bb_boundary(int reason);                                              
void slotmap_flush_all(void);                                                     
void slotmap_summary(SlotSummary *out);                            
int  slotmap_has_call(void);

                                
                                                    
                                                              
                                                                        
                                                       
                                                     
                                                                                
int  slotmap_plan_regs(int has_call);
                                                                
                                               
                                                                 
                                                         
                                                               
                                           
void slotmap_promote_params(void);
                                                     
                                                                
                                       
int  slotmap_slot_needs_load(int off);
                                                          
void slotmap_set_no_regs(int on);
int  slotmap_regs_allocated(int *out, int cap);

                                                
                                                                     
                                                                               
                                                                                       
                                                                         
                           
                                                                     
                                                                          
                                                               
                                            
typedef struct {
  int base_off;                                
  int scale;                                                                  
  int has_idx;                                        
  int cidx;                              
} ElemAddr;

void slot_elem_lea(Buf *b, const ElemAddr *ea);                                
void slot_elem_add_imm(Buf *b, const ElemAddr *ea, int imm);                           
void slot_elem_and_imm(Buf *b, const ElemAddr *ea, int imm);                           
void slot_elem_add_slot(Buf *b, const ElemAddr *ea, int src_off);                                   
void slot_elem_inc(Buf *b, const ElemAddr *ea);                                   
void slot_elem_dec(Buf *b, const ElemAddr *ea);                                   
void slot_elem_add_to_reg(Buf *b, const ElemAddr *ea, int dst_off);                                 

                                     
void slot_load_ptr_rcx64(Buf *b, int off);                                
void slot_lea_ptr_idx_rax(Buf *b, int scale);                           
                                                                         
                                                                            
                                                 
void slot_lea_ptr_disp_rax(Buf *b, long disp);

                                                           
                                                                           
                                                     
                                              
                                                                  
                                                   
bool slot_cmp_slots(Buf *b, int lhs_off, int rhs_off);            
bool slot_cmp_slot_imm(Buf *b, int off, int imm);                                     

                                                                 
                                                                          
                                                                                    
                                                                               
                                                      
                                                                
                                                      
                                                                
                                          
                                                                   
                                                 

                                                      
                                                               
                                                     
                                                    
                                                        
int  slotmap_kind_of(int off);                                                             
void slot_self_add_imm(Buf *b, int off, int imm);                             
void slot_self_sub_imm(Buf *b, int off, int imm);                        
void slot_self_add_slot(Buf *b, int off, int other);                      
void slot_self_and_imm(Buf *b, int off, int imm);                        

                                                
void slot_lea_rax(Buf *b, int off);                   
void slot_load_eax(Buf *b, int off);                       
void slot_store_eax(Buf *b, int off);                
void slot_load_ecx(Buf *b, int off);                       
void slot_load_rcx64(Buf *b, int off);                                   
void slot_load_rax64(Buf *b, int off);                     
void slot_store_rax64(Buf *b, int off);                    
void slot_load_byte(Buf *b, int off);                          
void slot_store_byte(Buf *b, int off);                 
void slot_load_dbl(Buf *b, int off);                         
void slot_store_dbl(Buf *b, int off);                        
void slot_store_dbl_xmm(Buf *b, int off, int xi);                             
void slot_inc_mem(Buf *b, int off);                            
void slot_dec_mem(Buf *b, int off);                            
void slot_inc_byte(Buf *b, int off);                       
void slot_dec_byte(Buf *b, int off);                
                                    
void slot_store_ecx(Buf *b, int off);
void slot_store_edx(Buf *b, int off);
void slot_store_r8d(Buf *b, int off);
void slot_store_r9d(Buf *b, int off);
void slot_store_rcx64(Buf *b, int off);
void slot_store_rdx64(Buf *b, int off);
void slot_store_r8_64(Buf *b, int off);
void slot_store_r9_64(Buf *b, int off);

                                                         
                                               
void slotmap_stats_access(int off, int wide, int insns);

#endif
