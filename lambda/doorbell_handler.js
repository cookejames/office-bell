const AWS = require('aws-sdk');
const querystring = require('querystring');
const crypto = require('crypto');

// AWS IoT Data Plane endpoint
const iotEndpoint = process.env.IOT_ENDPOINT;
const mqttTopic = process.env.MQTT_TOPIC;
const slackSigningSecret = process.env.SLACK_SIGNING_SECRET;

// Create IoT Data client
const iotData = new AWS.IotData({
  endpoint: iotEndpoint
});

/**
 * Verify Slack request signature
 * @param {string} signature - X-Slack-Signature header value
 * @param {string} timestamp - X-Slack-Request-Timestamp header value
 * @param {string} body - Raw request body (as received, may be base64 encoded)
 * @param {boolean} isBase64Encoded - Whether the body is base64 encoded
 * @returns {boolean} - True if signature is valid
 */
function verifySlackSignature(signature, timestamp, body, isBase64Encoded) {
  if (!slackSigningSecret) {
    console.warn('SLACK_SIGNING_SECRET not set, skipping signature verification');
    return true; // Allow if secret not configured (for development)
  }

  if (!signature || !timestamp) {
    console.error('Missing Slack signature or timestamp');
    return false;
  }

  // Check timestamp to prevent replay attacks (within 5 minutes)
  const currentTime = Math.floor(Date.now() / 1000);
  const requestTime = parseInt(timestamp, 10);
  if (Math.abs(currentTime - requestTime) > 300) {
    console.error('Request timestamp too old or too far in future');
    return false;
  }

  // For signature verification, we need the original body as Slack sent it
  // If Lambda base64 encoded it, we need to decode it first
  let bodyForVerification = body;
  if (isBase64Encoded) {
    try {
      bodyForVerification = Buffer.from(body, 'base64').toString('utf-8');
    } catch (e) {
      console.error('Failed to decode base64 body for signature verification:', e);
      return false;
    }
  }

  // Create the signature base string
  const sigBaseString = `v0:${timestamp}:${bodyForVerification}`;

  // Compute the signature
  const computedSignature = 'v0=' + crypto
    .createHmac('sha256', slackSigningSecret)
    .update(sigBaseString)
    .digest('hex');

  // Compare signatures using constant-time comparison to prevent timing attacks
  const providedSignature = signature.startsWith('v0=') ? signature : `v0=${signature}`;
  
  return crypto.timingSafeEqual(
    Buffer.from(computedSignature),
    Buffer.from(providedSignature)
  );
}

/**
 * Handle Slack command webhook and publish message to AWS IoT MQTT
 */
exports.handler = async (event, context) => {
  console.log('Event:', event);
  console.log('Context:', context);

  try {
    // Get headers (case-insensitive)
    const headers = event.headers || {};
    const getHeader = (name) => {
      const lowerName = name.toLowerCase();
      return headers[lowerName] || headers[name] || '';
    };

    const slackSignature = getHeader('x-slack-signature');
    const slackTimestamp = getHeader('x-slack-request-timestamp');
    
    // Get raw body for signature verification
    const rawBody = event.body || '';
    
    if (!rawBody) {
      console.error('Invalid request: missing body');
      return {
        statusCode: 400,
        body: JSON.stringify({
          response_type: 'ephemeral',
          text: 'Invalid request: missing body'
        })
      };
    }
    
    // Verify Slack signature before processing
    // Note: We pass isBase64Encoded flag so the function can decode if needed
    if (!verifySlackSignature(slackSignature, slackTimestamp, rawBody, event.isBase64Encoded === true)) {
      console.error('Invalid Slack signature');
      return {
        statusCode: 401,
        body: JSON.stringify({
          response_type: 'ephemeral',
          text: 'Unauthorized: Invalid signature'
        })
      };
    }
    
    // Now decode the body for processing
    // Slack sends form-encoded data, potentially base64 encoded
    let bodyStr = rawBody;
    
    // Check if body is base64 encoded and decode if necessary
    // Lambda Function URLs may send base64 encoded bodies
    // Note: For signature verification, we use the raw body, but for processing we decode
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
