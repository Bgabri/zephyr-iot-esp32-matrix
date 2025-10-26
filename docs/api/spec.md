## Schemas
```
type Color = {
    r: Int
    g: Int
    b: Int
}

type Error = {
    status: Int
    msg: String
    error: String
}
```

## Endpoints

### /sensor/temp
`GET` Request:
> Response
> ```
> 200: Success
> {
>   t: Float    
> }
> ```
> ```
> 400: Bad req
> 500: Internal err
> 503: Sensor unavailable
> ```
### /sensor/accel
`GET` Request:
> Response
> ```
> 200: Success
> {
>   x: Float
>   y: Float
>   z: Float
> }
> ```
> ```
> 400: Bad req
> 500: Internal err
> 503: Sensor unavailable
> ```
### /sensor/gyro
`GET` Request:
> Response
> ```
> 200: Success
> {
>   x: Float
>   y: Float
>   z: Float
> }
> ```
> ```
> 400: Bad req
> 500: Internal err
> 503: Sensor unavailable
> ```
### /display
`GET` Request:
> Response:
> ```
> 200: Success
>
> {
>   w: Int
>   h: Int
>   off: Bool 
>   buffer: Array[UInt32]
> }
>  ```
> ```
> 400: Bad req
> 500: Internal err
> 503: Display unavailable
> ```

`PUT` Request:
> ```
> {
>   off?: Bool 
>   buffer?: Array[UInt32]
> }
>  ```
> Response:
> ```
> 200: Success
> 400: Bad req
> 500: Internal err
> 503: Display unavailable
> ```



### /display/pixel
`GET` Request:
> ```
> {
>     x: Int,
>     y: Int
> }
> ```
> Response
> ```
> 200
> {
>     x: Int
>     y: Int
>     c: Color
> }
> ```
> ```
> 400: Bad req
> 500: Internal err
> 503: Display unavailable
> ```
`PUT` Request: 
> ```
> {
>     x: Int
>     y: Int
>     c: Color
> }
> ```
> Response
> ```
> 200
> ```
> ```
> 400: Bad req
> 500: Internal err
> 503: Display unavailable
> ```