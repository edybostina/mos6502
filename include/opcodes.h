#ifndef OPCODES_H
#define OPCODES_H

#define OP_NOP 0xEA

// access
#define OP_LDA_IMM   0xA9
#define OP_LDA_ZP0   0xA5
#define OP_LDA_ZP0_X 0xB5
#define OP_LDA_ABS   0xAD
#define OP_LDA_ABS_X 0xBD
#define OP_LDA_ABS_Y 0xB9
#define OP_LDA_IND_X 0xA1
#define OP_LDA_IND_Y 0xB1

#define OP_STA_ZP0   0x85
#define OP_STA_ZP0_X 0x95
#define OP_STA_ABS   0x8D
#define OP_STA_ABS_X 0x9D
#define OP_STA_ABS_Y 0x99
#define OP_STA_IND_X 0x81
#define OP_STA_IND_Y 0x91

#define OP_LDX_IMM   0xA2
#define OP_LDX_ZP0   0xA6
#define OP_LDX_ZP0_Y 0xB6
#define OP_LDX_ABS   0xAE
#define OP_LDX_ABS_Y 0xBE

#define OP_STX_ZP0   0x86
#define OP_STX_ZP0_Y 0x96
#define OP_STX_ABS   0x8E

#define OP_LDY_IMM   0xA0
#define OP_LDY_ZP0   0xA4
#define OP_LDY_ZP0_X 0xB4
#define OP_LDY_ABS   0xAC
#define OP_LDY_ABS_X 0xBC

#define OP_STY_ZP0   0x84
#define OP_STY_ZP0_X 0x94
#define OP_STY_ABS   0x8C

// transfer
#define OP_TAX 0xAA
#define OP_TXA 0x8A

#define OP_TAY 0xA8
#define OP_TYA 0x98

// arithmetic
#define OP_ADC_IMM   0x69 // nice
#define OP_ADC_ZP0   0x65
#define OP_ADC_ZP0_X 0x75
#define OP_ADC_ABS   0x6D
#define OP_ADC_ABS_X 0x7D
#define OP_ADC_ABS_Y 0x79
#define OP_ADC_IND_X 0x61
#define OP_ADC_IND_Y 0x71

#define OP_SBC_IMM   0xE9
#define OP_SBC_ZP0   0xE5
#define OP_SBC_ZP0_X 0xF5
#define OP_SBC_ABS   0xED
#define OP_SBC_ABS_X 0xFD
#define OP_SBC_ABS_Y 0xF9
#define OP_SBC_IND_X 0xE1
#define OP_SBC_IND_Y 0xF1

#define OP_INC_ZP0   0xE6
#define OP_INC_ZP0_X 0xF6
#define OP_INC_ABS   0xEE
#define OP_INC_ABS_X 0xFE

#define OP_DEC_ZP0   0xC6
#define OP_DEC_ZP0_X 0xD6
#define OP_DEC_ABS   0xCE
#define OP_DEC_ABS_X 0xDE

#define OP_INX 0xE8
#define OP_DEX 0xCA
#define OP_INY 0xC8
#define OP_DEY 0x88

// shift
#define OP_ASL_ACC   0x0A
#define OP_ASL_ZP0   0x06
#define OP_ASL_ZP0_X 0x16
#define OP_ASL_ABS   0x0E
#define OP_ASL_ABS_X 0x1E

#define OP_LSR_ACC   0x4A
#define OP_LSR_ZP0   0x46
#define OP_LSR_ZP0_X 0x56
#define OP_LSR_ABS   0x4E
#define OP_LSR_ABS_X 0x5E

#define OP_ROL_ACC   0x2A
#define OP_ROL_ZP0   0x26
#define OP_ROL_ZP0_X 0x36
#define OP_ROL_ABS   0x2E
#define OP_ROL_ABS_X 0x3E

#define OP_ROR_ACC   0x6A
#define OP_ROR_ZP0   0x66
#define OP_ROR_ZP0_X 0x76
#define OP_ROR_ABS   0x6E
#define OP_ROR_ABS_X 0x7E

// bitwise
#define OP_AND_IMM   0x29
#define OP_AND_ZP0   0x25
#define OP_AND_ZP0_X 0x35
#define OP_AND_ABS   0x2D
#define OP_AND_ABS_X 0x3D
#define OP_AND_ABS_Y 0x39
#define OP_AND_IND_X 0x21
#define OP_AND_IND_Y 0x31

#define OP_ORA_IMM   0x09
#define OP_ORA_ZP0   0x05
#define OP_ORA_ZP0_X 0x15
#define OP_ORA_ABS   0x0D
#define OP_ORA_ABS_X 0x1D
#define OP_ORA_ABS_Y 0x19
#define OP_ORA_IND_X 0x01
#define OP_ORA_IND_Y 0x11

#define OP_EOR_IMM   0x49
#define OP_EOR_ZP0   0x45
#define OP_EOR_ZP0_X 0x55
#define OP_EOR_ABS   0x4D
#define OP_EOR_ABS_X 0x5D
#define OP_EOR_ABS_Y 0x59
#define OP_EOR_IND_X 0x41
#define OP_EOR_IND_Y 0x51

#define OP_BIT_ZP0 0x24
#define OP_BIT_ABS 0x2C

// compare
#define OP_CMP_IMM   0xC9
#define OP_CMP_ZP0   0xC5
#define OP_CMP_ZP0_X 0xD5
#define OP_CMP_ABS   0xCD
#define OP_CMP_ABS_X 0xDD
#define OP_CMP_ABS_Y 0xD9
#define OP_CMP_IND_X 0xC1
#define OP_CMP_IND_Y 0xD1

#define OP_CPX_IMM 0xE0
#define OP_CPX_ZP0 0xE4
#define OP_CPX_ABS 0xEC

#define OP_CPY_IMM 0xC0
#define OP_CPY_ZP0 0xC4
#define OP_CPY_ABS 0xCC

// branch
#define OP_BPL 0x10
#define OP_BMI 0x30
#define OP_BVC 0x50
#define OP_BVS 0x70
#define OP_BCC 0x90
#define OP_BCS 0xB0
#define OP_BNE 0xD0
#define OP_BEQ 0xF0

// jump
#define OP_JMP_ABS 0x4C
#define OP_JMP_IND 0x6C

#define OP_JSR 0x20
#define OP_RTS 0x60

#define OP_BRK 0x00
#define OP_RTI 0x40

// stack
#define OP_PHP 0x08
#define OP_PLP 0x28
#define OP_PHA 0x48
#define OP_PLA 0x68

#define OP_TSX 0xBA
#define OP_TXS 0x9A

// flags
#define OP_CLC 0x18
#define OP_SEC 0x38
#define OP_CLI 0x58
#define OP_SEI 0x78
#define OP_CLV 0xB8
#define OP_CLD 0xD8
#define OP_SED 0xF8

// The rest are unofficial: not designed, but what the chip does when several of
// its parts are told to work at once. The names are the ones nestest.log uses, or
// else the most common ones.

// unofficial: read, change and write back, then use the result
#define OP_SLO_ZP0   0x07
#define OP_SLO_ZP0_X 0x17
#define OP_SLO_ABS   0x0F
#define OP_SLO_ABS_X 0x1F
#define OP_SLO_ABS_Y 0x1B
#define OP_SLO_IND_X 0x03
#define OP_SLO_IND_Y 0x13

#define OP_RLA_ZP0   0x27
#define OP_RLA_ZP0_X 0x37
#define OP_RLA_ABS   0x2F
#define OP_RLA_ABS_X 0x3F
#define OP_RLA_ABS_Y 0x3B
#define OP_RLA_IND_X 0x23
#define OP_RLA_IND_Y 0x33

#define OP_SRE_ZP0   0x47
#define OP_SRE_ZP0_X 0x57
#define OP_SRE_ABS   0x4F
#define OP_SRE_ABS_X 0x5F
#define OP_SRE_ABS_Y 0x5B
#define OP_SRE_IND_X 0x43
#define OP_SRE_IND_Y 0x53

#define OP_RRA_ZP0   0x67
#define OP_RRA_ZP0_X 0x77
#define OP_RRA_ABS   0x6F
#define OP_RRA_ABS_X 0x7F
#define OP_RRA_ABS_Y 0x7B
#define OP_RRA_IND_X 0x63
#define OP_RRA_IND_Y 0x73

#define OP_DCP_ZP0   0xC7
#define OP_DCP_ZP0_X 0xD7
#define OP_DCP_ABS   0xCF
#define OP_DCP_ABS_X 0xDF
#define OP_DCP_ABS_Y 0xDB
#define OP_DCP_IND_X 0xC3
#define OP_DCP_IND_Y 0xD3

#define OP_ISB_ZP0   0xE7
#define OP_ISB_ZP0_X 0xF7
#define OP_ISB_ABS   0xEF
#define OP_ISB_ABS_X 0xFF
#define OP_ISB_ABS_Y 0xFB
#define OP_ISB_IND_X 0xE3
#define OP_ISB_IND_Y 0xF3

// unofficial: two registers at once
#define OP_SAX_ZP0   0x87
#define OP_SAX_ZP0_Y 0x97
#define OP_SAX_ABS   0x8F
#define OP_SAX_IND_X 0x83

#define OP_LAX_ZP0   0xA7
#define OP_LAX_ZP0_Y 0xB7
#define OP_LAX_ABS   0xAF
#define OP_LAX_ABS_Y 0xBF
#define OP_LAX_IND_X 0xA3
#define OP_LAX_IND_Y 0xB3

#define OP_LAS_ABS_Y 0xBB

// unofficial: immediate
#define OP_ANC_IMM  0x0B
#define OP_ANC2_IMM 0x2B
#define OP_ALR_IMM  0x4B
#define OP_ARR_IMM  0x6B
#define OP_SBX_IMM  0xCB

#define OP_USBC_IMM 0xEB

// unofficial: unstable
#define OP_ANE_IMM   0x8B
#define OP_LXA_IMM   0xAB
#define OP_SHA_ABS_Y 0x9F
#define OP_SHA_IND_Y 0x93

#define OP_TAS_ABS_Y 0x9B
#define OP_SHY_ABS_X 0x9C
#define OP_SHX_ABS_Y 0x9E

// unofficial: do nothing, some after a read
#define OP_NOP_1A 0x1A
#define OP_NOP_3A 0x3A
#define OP_NOP_5A 0x5A
#define OP_NOP_7A 0x7A
#define OP_NOP_DA 0xDA
#define OP_NOP_FA 0xFA

#define OP_NOP_80 0x80
#define OP_NOP_82 0x82
#define OP_NOP_89 0x89
#define OP_NOP_C2 0xC2
#define OP_NOP_E2 0xE2
#define OP_NOP_04 0x04
#define OP_NOP_44 0x44
#define OP_NOP_64 0x64
#define OP_NOP_14 0x14
#define OP_NOP_34 0x34
#define OP_NOP_54 0x54
#define OP_NOP_74 0x74
#define OP_NOP_D4 0xD4
#define OP_NOP_F4 0xF4
#define OP_NOP_0C 0x0C
#define OP_NOP_1C 0x1C
#define OP_NOP_3C 0x3C
#define OP_NOP_5C 0x5C
#define OP_NOP_7C 0x7C
#define OP_NOP_DC 0xDC
#define OP_NOP_FC 0xFC

// unofficial: stop the CPU until a reset
#define OP_JAM_02 0x02
#define OP_JAM_12 0x12
#define OP_JAM_22 0x22
#define OP_JAM_32 0x32
#define OP_JAM_42 0x42
#define OP_JAM_52 0x52
#define OP_JAM_62 0x62
#define OP_JAM_72 0x72
#define OP_JAM_92 0x92
#define OP_JAM_B2 0xB2
#define OP_JAM_D2 0xD2
#define OP_JAM_F2 0xF2

#endif // OPCODES_H
