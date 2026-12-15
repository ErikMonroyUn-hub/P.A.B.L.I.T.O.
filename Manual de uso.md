# Manual de uso – Monitor de suelo

Este dispositivo mide el estado de tu suelo y te muestra los resultados en tu celular o computador por **Bluetooth**, en una página web que los interpreta y te da recomendaciones.

> Este manual es solo para **usar** el dispositivo. La información de ensamblaje está en el resto de este repositorio.

## Acceso a la página

👉 **https://p-a-b-l-i-t-o.netlify.app/**

No necesitas instalar nada. Solo abre el enlace en tu navegador.

## ¿Qué mide?

| Medida | Qué es | Unidad |
|---|---|---|
| **pH** | Qué tan ácido o alcalino es el suelo (7 es neutro) | pH |
| **Humedad** | Cuánta agua hay en el suelo | % |
| **Temperatura** | Qué tan caliente o frío está el suelo | °C |
| **Conductividad** | Cantidad aproximada de sales disueltas (nutrientes) | µS/cm |

## Antes de empezar

- El dispositivo encendido (con batería o conectado por USB).
- Un celular o computador con **Bluetooth** activado.
- Un navegador compatible con Bluetooth web, como **Google Chrome** o **Microsoft Edge**. En iPhone los navegadores suelen no permitir esta función.
- En Android, tener la **ubicación** activada (el sistema la pide para buscar dispositivos Bluetooth).

## Paso a paso

1. **Enciende el dispositivo** y colócalo cerca de tu celular o computador.
2. **Entra a la página:** https://p-a-b-l-i-t-o.netlify.app/
3. **Elige tu cultivo y tu región de Colombia** en los selectores de la parte superior. Así las recomendaciones se ajustan a lo que estás sembrando y a dónde estás.
4. Pulsa **Conectar por Bluetooth**.
5. En la ventana que aparece, selecciona **ESP32-Sensores** y acepta.
6. Cuando el estado cambie de *Sin conexión* a conectado, verás las medidas actualizándose cada segundo.
7. **Introduce los sensores en el suelo** donde quieras medir y espera unos segundos a que los valores se estabilicen.
8. Lee el resultado en **Calidad del suelo** y consulta al asistente si quieres recomendaciones.

## Cómo leer los resultados

- **pH:** menos de 7 es suelo ácido, 7 es neutro y más de 7 es alcalino. Cada cultivo prefiere un rango distinto.
- **Humedad:** cerca de 0 % es suelo seco; cerca de 100 %, suelo muy mojado.
- **Temperatura:** es la temperatura del suelo en el punto donde está el sensor.
- **Conductividad:** valores más altos indican más sales disueltas. Úsala para comparar un mismo terreno en el tiempo.
- **Calidad del suelo:** es un resumen que la página calcula con las cuatro medidas. Mientras no hay conexión dice *esperando datos*.
- Si una medida aparece como `--`, el sensor aún no envía datos o no está leyendo bien (ver "Problemas frecuentes").

> **Importante:** en la versión de prueba actual, el **pH puede ser simulado** y la **conductividad es una estimación**. Úsalos como referencia y no tomes decisiones importantes de cultivo solo con ellos hasta que estén calibrados.

## Asistente P.A.B.L.I.T.O.

En la parte inferior de la página hay un asistente de chat. Primero elige tu **cultivo** y tu **región**, y luego puedes preguntarle, por ejemplo:

- Por las mediciones de tu suelo.
- Qué hacer según los resultados.
- Qué cultivo te conviene.

Escribe **ayuda** para ver ejemplos de preguntas.

## Recomendaciones de uso

- Mide siempre en el mismo punto y a la misma profundidad si quieres comparar resultados.
- No metas la parte electrónica de los sensores ni el dispositivo en el agua.
- Evita clavar los sensores contra piedras o suelo muy duro.
- Al terminar, limpia los sensores con un paño húmedo y sécalos.
- Mantén el electrodo de pH húmedo, según las instrucciones de su fabricante.
- Guarda el dispositivo en un lugar seco.

## Problemas frecuentes

| Qué pasa | Qué hacer |
|---|---|
| No aparece **ESP32-Sensores** en la lista | Revisa que el dispositivo esté encendido, que el Bluetooth esté activo (y la ubicación en Android) y vuelve a pulsar *Conectar por Bluetooth*. |
| Se pierde la conexión | Acércate al dispositivo y vuelve a pulsar *Conectar por Bluetooth*. |
| No se puede conectar | Puede haber otro celular o computador conectado. Desconéctalo e inténtalo de nuevo. |
| Aparece `--` en una medida | Espera unos segundos. Si sigue igual, revisa que el sensor esté dentro del suelo; si persiste, avisa al equipo. |
| La página no ofrece conectar | Abre el enlace con Chrome o Edge desde un celular Android o un computador. |
| Los valores parecen extraños | Espera a que se estabilicen, limpia los sensores y vuelve a medir en otro punto. |
