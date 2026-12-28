/*
 * w25q64.c
 *
 *  Created on: Aug 22, 2026
 *      Author: Srivisweswara Mohan Santhi
 */

#include "w25qxx.h"
#include "scb.h"

extern QSPI_HandleTypeDef hqspi;

Status_TypeDef W25Qxx_ReadJedecId(uint8_t id[3]){

	if(QSPI_Command(&hqspi, &w25q_cmd_jedec_id, QSPI_FUNCTIONAL_MODE_INDIRECT_WRITE, 5000U) != ARM_OK){
		return ARM_ERROR;
	}

	if(QSPI_Receive(&hqspi, id, 5000U) != ARM_OK){
		return ARM_ERROR;
	}

	return ARM_OK;

}
Status_TypeDef W25Qxx_ReadQE(uint8_t* qereg){

	if(QSPI_Command(&hqspi, &w25q_cmd_read_sr2, QSPI_FUNCTIONAL_MODE_INDIRECT_WRITE, 5000U) != ARM_OK){
		return ARM_ERROR;
	}

	if(QSPI_Receive(&hqspi, qereg, 5000U) != ARM_OK){
		return ARM_ERROR;
	}

	*qereg = ((*qereg & 0x02U) >> 1U);

	return ARM_OK;
}


Status_TypeDef W25Qxx_Fast_ReadIO(void){

	if(QSPI_Command(&hqspi, &w25q_cmd_fast_read_quadio, QSPI_FUNCTIONAL_MODE_MEMORY_MAPPED, 5000U) != ARM_OK){
		return ARM_ERROR;
	}

	return ARM_OK;

}

void W25Qxx_Set_Address_Mode(void){

	uint8_t jedid[3] = {0};
	uint8_t qen = 0;

	W25Qxx_ReadJedecId(jedid);
	W25Qxx_ReadQE(&qen);

	if(jedid[0] == 0xEFU && jedid[1] == 0x40U && jedid[2] == 0x17U && qen == 0x01U){
		W25Qxx_Fast_ReadIO();
	}
}

Status_TypeDef W25Qxx_Init(void){

	W25Qxx_Set_Address_Mode();

	return ARM_OK;

}

/* Indirect operations used by the reserved settings journal. No chip erase. */
static bool settings_was_mapped;
static QSPI_CommandTypeDef storage_command(uint8_t instruction,uint32_t address,unsigned count,bool addressed)
{
    QSPI_CommandTypeDef c={0};
    c.Instruction=instruction;c.InstructionMode=QSPI_INSTRUCTION_1_LINE;
    c.Address=address;c.AddressSize=QSPI_AD_SIZE_24BIT;
    c.AddressMode=addressed?QSPI_ADDRESS_MODE_SINGLE_LINE:QSPI_ADDRESS_MODE_NONE;
    c.DataMode=count?QSPI_DATA_MODE_SINGLE_LINE:QSPI_DATA_MODE_NONE;c.NbData=count;
    return c;
}
bool W25Qxx_StorageBegin(void)
{
    settings_was_mapped=(hqspi.Instance->CCR&(3UL<<26))==QSPI_FUNCTIONAL_MODE_MEMORY_MAPPED;
    uint32_t start=Get_Tick();hqspi.Instance->CR|=2U;
    while((hqspi.Instance->CR&2U) || (hqspi.Instance->SR&(1UL<<5))){if(Get_Tick()-start>10U)return false;}
    hqspi.Instance->FCR=0x1BU;
    uint8_t id[3];
    if(W25Qxx_ReadJedecId(id)!=ARM_OK || id[0]!=0xEF || id[1]!=0x40 || id[2]!=0x17){
        if(settings_was_mapped)W25Qxx_Fast_ReadIO();
        return false;
    }
    return true;
}
void W25Qxx_StorageEnd(void)
{
    if(settings_was_mapped){
        W25Qxx_Fast_ReadIO();
        SCB_D_CACHE_INVALIDATE_BY_ADDR(0x907FE000U,8192U);
    }
}
bool W25Qxx_StorageRead(uint32_t address,void *data,unsigned bytes)
{
    if(address<0x7FE000U || address+bytes>0x800000U || !bytes)return false;
    QSPI_CommandTypeDef c=storage_command(0x03,address,bytes,true);
    return QSPI_Command(&hqspi,&c,QSPI_FUNCTIONAL_MODE_INDIRECT_WRITE,10)==ARM_OK &&
           QSPI_Receive(&hqspi,data,10)==ARM_OK;
}
static bool storage_status(uint8_t *status)
{
    QSPI_CommandTypeDef c=storage_command(0x05,0,1,false);
    return QSPI_Command(&hqspi,&c,QSPI_FUNCTIONAL_MODE_INDIRECT_WRITE,10)==ARM_OK &&
           QSPI_Receive(&hqspi,status,10)==ARM_OK;
}
int W25Qxx_StorageBusy(void)
{uint8_t status;if(!storage_status(&status))return -1;return status&1U?1:0;}
static bool storage_write_enable(void)
{
    QSPI_CommandTypeDef c=storage_command(0x06,0,0,false);uint8_t status;
    return QSPI_Command(&hqspi,&c,QSPI_FUNCTIONAL_MODE_INDIRECT_WRITE,10)==ARM_OK &&
           storage_status(&status) && (status&2U);
}
bool W25Qxx_StorageProgram(uint32_t address,const void *data,unsigned bytes)
{
    if(address<0x7FE000U || address+bytes>0x800000U || !bytes || bytes>256 ||
       (address&255U)+bytes>256 || !storage_write_enable())return false;
    QSPI_CommandTypeDef c=storage_command(0x02,address,bytes,true);
    if(QSPI_Command(&hqspi,&c,QSPI_FUNCTIONAL_MODE_INDIRECT_WRITE,10)!=ARM_OK)return false;
    const uint8_t *p=data;uint32_t start=Get_Tick();
    for(unsigned i=0;i<bytes;++i){
        while(((hqspi.Instance->SR>>8)&0x3FU)>=32U)if(Get_Tick()-start>10U)return false;
        *((volatile uint8_t *)&hqspi.Instance->DR)=p[i];
    }
    while(!(hqspi.Instance->SR&2U))if(Get_Tick()-start>10U)return false;
    hqspi.Instance->FCR=2U;return true;
}
bool W25Qxx_StorageErase(uint32_t address)
{
    if((address!=0x7FE000U && address!=0x7FF000U) || !storage_write_enable())return false;
    QSPI_CommandTypeDef c=storage_command(0x20,address,0,true);
    return QSPI_Command(&hqspi,&c,QSPI_FUNCTIONAL_MODE_INDIRECT_WRITE,10)==ARM_OK;
}
