/* MAME4WII
 *
 */
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include "libMame4Wii.h"

static mame4wii_opt_t options;
 
static void mame4wii_opt_init(void)
{
	options.reserved = MAME4WII_RESERVEDCODE;
	options.n_inputs = 2;
	options.f_gamecube_pad = 0;
	options.f_wiimote_joy = 1;
	options.f_nunchuck_joy = 0;
	options.f_ir_pointer = 1;
}

mame4wii_opt_t *mame4wii_opt_load(void)
{
	int fd;

	if( (fd = open(MAME4WII_OPTIONS,O_RDONLY)) == -1) {
		mame4wii_opt_init();	
		if( (fd = open(MAME4WII_OPTIONS,O_RDWR|O_CREAT,0666)) >= 0) {
			write(fd,&options,sizeof(options));
			close(fd);
		}
	}
	else {
		read(fd,&options,sizeof(options));
		close(fd);
	}
	return &options;
 }
 
int mame4wii_opt_save(void)
{
	int fd;

	if(options.reserved != MAME4WII_RESERVEDCODE) {
		errno = EINVAL;
		return -1;
	}
	if( (fd = open(MAME4WII_OPTIONS,O_RDWR|O_CREAT,0666)) >= 0) {
		write(fd,&options,sizeof(options));
		close(fd);
		return 0;
	}
	return -1;
 }
 