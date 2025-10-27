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
>   blank: Bool 
>   brightness: Int
>   buffer: Array[Int]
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
>   blank?: Bool 
>   brightness?: Int
>   buffer?: Array[Int]
> }
>  ```
> Response:
> ```
> 200: Success
> 400: Bad req
> 500: Internal err
> 503: Display unavailable
> ```


### /display/unblank
`PUT` Request:
> Response:
> ```
> 200: Success
> 400: Bad req
> 500: Internal err
> 503: Display unavailable
> ```

### /display/blank
`PUT` Request:
> Response:
> ```
> 200: Success
> 400: Bad req
> 500: Internal err
> 503: Display unavailable
> ```


### /display/reset
`PUT` Request:
> Response:
> ```
> 200: Success
> 400: Bad req
> 500: Internal err
> 503: Display unavailable
> ```

### /display/pixel

Query Parameters
> `x`: `Int` \
> `y`: `Int`
>

`GET` Request:
> Response
> ```
> 200
>   Color
> ```
> ```
> 400: Bad req
> 500: Internal err
> 503: Display unavailable
> ```
`PUT` Request: 
> ```
> Color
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