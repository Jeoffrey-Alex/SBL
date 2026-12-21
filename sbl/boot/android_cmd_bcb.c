// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (C) 2019 Eugeniu Rosca <rosca.eugeniu@gmail.com>
 *
 * Command to read/modify/write Android BCB fields
 */

#include "printf.h"
#include "android_ab.h"
#include "android_cmd.h"


static struct bootloader_message    *bcb       = NULL; 
static struct bootloader_message_ab *bl_msg_ab = NULL; 
static boolean bcb_loaded = FALSE;
static boolean bcb_need_stored = FALSE;


static int bcb_field_get(char *name, char **fieldp, int *sizep)
{
	if (!strcmp(name, "status")) {
		*fieldp = bcb->status;
		*sizep = sizeof(bcb->status);
	} else if (!strcmp(name, "stage")) {
		*fieldp = bcb->stage;
		*sizep = sizeof(bcb->stage);
	} else {
		printf("Error: Unknown bcb field '%s'\n", name);
		return -1;
	}

	return 0;
}

static int bcb_create_from_buffer(struct bootloader_message_ab *buffer,
							  struct bootloader_message **bcbp)
{
	uint64_t offset;

	if (!buffer || !bcbp) {
		printf("Invalid arguments\n");
		return -EINVAL;
	}

	offset = offsetof(struct bootloader_message_ab, message);
	*bcbp = (void *)buffer + offset;

	debug("BCB loaded from buffer successfully.\n");
	return 0;
}

static int bcb_load_from_buffer(void)
{
	struct bootloader_message_ab *buffer = NULL;
	struct bootloader_message *bcb_metadata = NULL;
	int ret = 0;

	ret = bootloader_message_ab_load(&buffer);
	if (ret < 0) {
		printf("Could not load BCB from buffer.\n");
		return ret;
	}

	ret = bcb_create_from_buffer(buffer, &bcb_metadata);
	if (ret < 0) {
		printf("Could not create BCB from buffer.\n");
		return ret;
	}

	bl_msg_ab = buffer;
	bcb = bcb_metadata;
	bcb_loaded = TRUE;

	printf("BCB loaded from buffer successfully.\n");
	return 0;
}

int do_bcb_load(void)
{
	int ret = 0;

	ret = bcb_load_from_buffer();
	if (ret < 0) {
		printf("Failed to load BCB\n");
		return -1;
	}

	return 0;
}

static int bcb_write_into_buffer(struct bootloader_message_ab *buffer, struct bootloader_message *bcbp)
{
	//ulong offset;

	if (!buffer || !bcbp) {
		printf("Invalid arguments\n");
		return -EINVAL;
	}

	//offset = offsetof(struct bootloader_message_ab, message);
	//memcpy((void *)buffer + offset, bcbp, sizeof(struct bootloader_message));
	return 0;
}

static int bcb_store_into_buffer(struct bootloader_message_ab *buffer, struct bootloader_message *bcbp)
{
	int ret;

	if (!buffer || !bcbp) {
		printf("Invalid arguments\n");
		return -EINVAL;
	}

	ret = bcb_write_into_buffer(buffer, bcbp);
	if (ret < 0) {
		printf("Unable to write BCB into buffer\n");
		return ret;
	}

	ret = bootloader_message_ab_store(buffer);
	if (ret < 0) {
		printf("Could not store AB-specific bootloader message.\n");
		return ret;
	}

	printf("BCB stored into buffer successfully.\n");
	return 0;
}

static int __bcb_set(const char *field_str, const char *value_str)
{
	char *field = NULL;
	int size = 0, len = 0, ret = 0;
	char str[32] = {0};
	char *tmp = NULL, *found = NULL;

	if (bcb_field_get((char *)field_str, &field, &size))
		return -1;

	len = ax_strlen(value_str);
	if (len >= size) {
		printf("Error: sizeof('%s') = %d >= %d = sizeof(bcb->%s)\n", value_str, len, size, field_str);
		return -1;
	}

	if (len >= sizeof(str)) {
		printf("Error: sizeof('%s') = %d >= %d = sizeof(str)\n", value_str, len, sizeof(str));
		return -1;
	}
	strncpy(str, value_str, sizeof(str));

	tmp = str;
	field[0] = '\0';
	while ((found = strsep(&tmp, ":"))) {
		if (field[0] != '\0')
			strcat(field, "\n");
		strcat(field, found);
	}
	bcb_need_stored = TRUE;

	if (bcb_need_stored && bcb_loaded) {  /* Store the BCB if it has been modified */
		ret = bcb_store_into_buffer(bl_msg_ab, bcb);
		if (ret < 0) {
			printf("Unable to store BCB\n");
			return -1;
		}
		bcb_need_stored = FALSE;
	}

	return 0;
}

int do_bcb_set(const char *field_str, const char *value_str)
{
	if (!bcb_loaded) {
		printf("\n ** No loaded BCB metadata **\n\n");
		return -1;
	}

	if (NULL == field_str || NULL == value_str) {
		printf("do_bcb_set failed, input param is NULL\n");
		return -1;
	}

	return __bcb_set(field_str, value_str);
}

int do_bcb_clear(const char *field_str)
{
	int size = 0, ret = 0;
	char *field = NULL;

	if (!bcb_loaded) {
		printf("\n ** No loaded BCB metadata **\n\n");
		return -1;
	}

	if (NULL == field_str) {
		memset(bcb, 0, sizeof(struct bootloader_message));
		bcb_need_stored = TRUE;

		if (bcb_need_stored && bcb_loaded) {  /* Store the BCB if it has been modified */
			ret = bcb_store_into_buffer(bl_msg_ab, bcb);
			if (ret < 0) {
				printf("Unable to store BCB\n");
				return -1;
			}
			bcb_need_stored = FALSE;
		}
		return 0;
	}

	if (bcb_field_get((char *)field_str, &field, &size))
		return -1;

	memset(field, 0, size);
	bcb_need_stored = TRUE;

	if (bcb_need_stored && bcb_loaded) {  /* Store the BCB if it has been modified */
		ret = bcb_store_into_buffer(bl_msg_ab, bcb);
		if (ret < 0) {
			printf("Unable to store BCB\n");
			return -1;
		}
		bcb_need_stored = FALSE;
	}

	return 0;
}

int do_bcb_dump(const char *field_str)
{
	int size = 0;
	char *field = NULL;

	if (!bcb_loaded) {
		printf("\n ** No loaded BCB metadata **\n\n");
		return -1;
	}

	if (NULL == field_str) {
		dump_reg((unsigned int)(bcb->status), sizeof(bcb->status));
		dump_reg((unsigned int)(bcb->stage),  sizeof(bcb->stage));
		
		return 0;
	}

	if (bcb_field_get((char *)field_str, &field, &size))
		return -1;

	dump_reg((unsigned int)field,  32);

	return 0;
}

int do_bcb_store(void)
{
	int ret = 0;

	if (!bcb_loaded) {
		printf("No BCB loaded. Please load it first.\n");
		return -1;
	}

	ret = bcb_store_into_buffer(bl_msg_ab, bcb);
	if (ret < 0) {
		printf("Failed to store BCB\n");
		return -1;
	}

	return 0;
}


/* Help Introduction about abc cmd equivalent APIs to Manage A/B metadata:
	"bcb load  -> load BCB"
				API: do_bcb_load
	"bcb store -> store BCB"
				API: do_bcb_store
	"bcb dump [<field>] -> dump BCB <field> or all fields"
				API: do_bcb_dump
	"bcb set <field> <val> -> set BCB <field> to <val>"
				API: do_bcb_set
	"bcb clear [<field>]   -> clear BCB <field> or all fields"
				API: do_bcb_clear
	"\n"
	"Legend:\n"
	"<field>      - only support one of {status,stage}\n"
	"<val>        - string/text provided as input to bcb {set,test}\n"
	"               NOTE: any ':' character in <val> will be replaced by line feed\n"
	"               during 'bcb set' and used as separator by upper layers\n"
*/
