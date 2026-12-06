// GET
function doGet( event ) {
  return( createResponse( { status: "ok", mensaje: "Working!" } ) )
}

// POST
function doPost ( event ) {
  registerLog( "POST", event )
  return( createResponse( { status: "ok", mensaje: "POST recibido correctamente" } ) )
}

function registerLog ( method, event ) {
  const hoja = SpreadsheetApp.getActiveSpreadsheet().getActiveSheet()
  const data = ( event && event.postData ? JSON.parse( event.postData.contents ) : {} )

  const client = ( data.client.trim().toLowerCase() === "esp32-wokwi" ? "ESP32 - Wokwi" : "Desconocido" )
  const localDate = new Date().toLocaleString( "es-CO", { timeZone: "America/Bogota", } )
  const windows_label = data.windows_status ? "ABIERTAS" : "CERRADAS"
  const day_label = data.day_status ? "SÍ" : "NO"
  const light_level = `${data.light_level}%`

  const log = {
    fecha: localDate,
    metodo: method,
    cliente: client,
    es_dia: day_label,
    nivel_luz: light_level,
    estado_ventanas: windows_label,
    // angulo_servo_inzquierdo: data.angulo_servo_inzquierdo,
    // angulo_servo_derecho: data.angulo_servo_derecho,
  }

  // Apps Script console
  console.log( "Data:", log )

  // Google Sheets
  const sheet_values = Object.values( log )
  hoja.appendRow( sheet_values )
}

function createResponse ( datos ) {
  return(
    ContentService
      .createTextOutput( JSON.stringify( datos ) )
      .setMimeType( ContentService.MimeType.JSON )
  )
}
