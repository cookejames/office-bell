const AWS = require('aws-sdk');
const querystring = require('querystring');

// AWS IoT Data Plane endpoint
const iotEndpoint = process.env.IOT_ENDPOINT;
const mqttTopic = process.env.MQTT_TOPIC;

// Create IoT Data client
const iotData = new AWS.IotData({
  endpoint: iotEndpoint
});

/**
 * Handle Slack command webhook and publish message to AWS IoT MQTT
 */
exports.handler = async (event, context) => {
  console.log('Event:', event);
  console.log('Context:', context);

  // TODO add Slack verification token check
  /*
  if (event.headers['x-slack-signature'] !== process.env.SLACK_VERIFICATION_TOKEN) {
    return {
      statusCode: 401,
      body: JSON.stringify({
        response_type: 'ephemeral',
        text: 'Unauthorized'
      })
    };
  }
  */
 
  try {
    // Slack sends form-encoded data, potentially base64 encoded
    let bodyStr = event.body || '';
    
    if (!bodyStr) {
      console.error('Invalid request: missing body');
      return {
        statusCode: 400,
        body: JSON.stringify({
          response_type: 'ephemeral',
          text: 'Invalid request: missing body'
        })
      };
    }
    
    // Check if body is base64 encoded and decode if necessary
    // Lambda Function URLs may send base64 encoded bodies
    if (event.isBase64Encoded === true) {
      try {
        bodyStr = Buffer.from(bodyStr, 'base64').toString('utf-8');
        console.log('Decoded base64 body (isBase64Encoded flag set)');
      } catch (e) {
        console.error('Failed to decode base64 body:', e);
      }
    } else {
      // Try to detect if it's base64 by attempting to decode
      // Base64 strings are typically longer and don't contain spaces
      // URL-encoded data typically contains = and & characters
      if (!bodyStr.includes('=') && !bodyStr.includes('&') && bodyStr.length > 20) {
        try {
          const decoded = Buffer.from(bodyStr, 'base64').toString('utf-8');
          // If decoding produces valid URL-encoded data, use it
          if (decoded.includes('=') && decoded.includes('&')) {
            bodyStr = decoded;
            console.log('Decoded base64 body (auto-detected)');
          }
        } catch (e) {
          // Not valid base64, use original body
          console.log('Body is not base64 encoded, using as-is');
        }
      }
    }
    
    // Parse URL-encoded form data
    const body = querystring.parse(bodyStr);
    
    // Extract Slack command details
    const command = body.command || '';
    const text = body.text || '';
    const userName = body.user_name || 'unknown';
    
    // Verify it's the /bell command
    if (command !== '/bell') {
      console.error('Invalid command:', command);
      return {
        statusCode: 400,
        body: JSON.stringify({
          response_type: 'ephemeral',
          text: 'Invalid command. Use /bell to ring the doorbell.'
        })
      };
    }
    
    // Publish message to IoT Core
    const message = {
      action: 'ring',
      timestamp: context.awsRequestId,
      triggered_by: userName,
      message: text || 'Doorbell rung!'
    };
    
    const params = {
      topic: mqttTopic,
      qos: 1,
      payload: JSON.stringify(message)
    };
    
    await iotData.publish(params).promise();
    
    console.log('Published message to IoT Core');
    return {
      statusCode: 200,
      body: JSON.stringify({
        response_type: 'in_channel',
        text: `🔔 Doorbell rung by ${userName}!`
      })
    };
    
  } catch (error) {
    console.error('Error:', error);
    
    // Handle AWS SDK errors
    if (error.code) {
      console.error(`AWS Error: ${error.code} - ${error.message}`);
      return {
        statusCode: 500,
        body: JSON.stringify({
          response_type: 'ephemeral',
          text: 'Error: Failed to ring doorbell. Please try again.'
        })
      };
    }
    
    // Handle other errors
    console.error('Error:', error);
    return {
      statusCode: 500,
      body: JSON.stringify({
        response_type: 'ephemeral',
        text: `Error: ${error.message}`
      })
    };
  }
};
