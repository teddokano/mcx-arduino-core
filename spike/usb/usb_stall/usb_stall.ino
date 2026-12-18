/*
 *  What SerialUSB does when the PC isn't listening, for stall_test.py.
 *  Results go out on Serial (the MCU-Link).
 */
static uint8_t	block[ 1024 ];

static void timedWrite( const char *what, int blocks )
{
	uint32_t	sent	= 0;
	uint32_t	start	= millis();

	for ( int i = 0; i < blocks; i++ )
	{
		size_t	n	= SerialUSB.write( block, sizeof( block ) );
		sent	+= n;
		if ( n < sizeof( block ) )
			break;
	}
	Serial.print( what );
	Serial.print( " sent " );
	Serial.print( sent );
	Serial.print( " ms " );
	Serial.println( millis() - start );
}

void setup()
{
	Serial.begin( 115200 );
	SerialUSB.begin();
}

void loop()
{
	static uint32_t	last;

	if ( !SerialUSB && millis() - last > 500 )
	{
		last	= millis();
		timedWrite( "closed", 1 );
	}

	switch ( SerialUSB.read() )
	{
	case 'w':
		timedWrite( "unread", 8192 );
		break;
	case 'r':	// then 20000 bytes of a count, which wait for 2s
	{
		uint32_t	got	= 0;
		uint32_t	wrong	= 0;

		delay( 2000 );
		uint32_t	t	= millis();
		while ( got < 20000 && millis() - t < 3000 )
			if ( SerialUSB.available() )
				wrong	+= SerialUSB.read() != (uint8_t)( got++ * 7 );
		Serial.print( "late got " );
		Serial.print( got );
		Serial.print( " wrong " );
		Serial.println( wrong );
		break;
	}
	case 'f':
		SerialUSB.print( "tail" );
		SerialUSB.flush();
		SerialUSB.end();
		delay( 1000 );
		SerialUSB.begin();
		Serial.println( "back" );
		break;
	}
}
