export default defineComponent( {
  async run( { steps, $ } ) {
    const data = steps.trigger.event.body;
    const method = steps.trigger.event.method
    const client_header = steps.trigger.event.headers[ "user-agent" ]
    const client = ( client_header.trim().toLowerCase() === 'esp32httpclient' ? 'ESP32 - Wokwi' : 'Desconocido' )

    const localDate = new Date().toLocaleString( "es-CO", { timeZone: "America/Bogota" } )
    const windows_label = ( data.windows_status ? "ABIERTAS" : "CERRADAS" )
    const day_label = ( data.day_status ? "SÍ" : "NO" )
    const light_level = `${data.light_level}%`

    // Servo angles
    const left_servo_angle = data.left_servo_angle
    const right_servo_angle = data.right_servo_angle

    const result = {
      fecha: localDate,
      metodo: method,
      cliente: client,
      es_dia: day_label,
      nivel_luz: light_level,
      estado_ventanas: windows_label,
    }
    
    return( result )
  }
} );
